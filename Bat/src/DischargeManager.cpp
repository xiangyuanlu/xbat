#include <DischargeManager.h>
#include <ConfigSystem.h>
#include <Transfer/XbusManager.h>
#include <UtilFile.h>
#include <UtilString.h>
#include <UtilTime.h>
#include <XbatDefine.h>
#include <spdlog/spdlog.h>
#include <ConfigLanguage.h>
#include "fmt/format.h"
#include <UtilTime.h>

#include <thread>

using namespace Xbat::Config;
using namespace Xbat::Transfer;
using namespace Xbat::Util;
using namespace std;

namespace Xbat {

bool sortStartTime(const DischargeInfo& d1,
                   const DischargeInfo& d2) {
  return d1.startTime_ > d2.startTime_;
}

  // int group_;                   //组号
  // int64_t startTime_ = 0;       //告警时间
  // int64_t stopTime_ = 0;        //恢复时间
  // int sustain_ = 0;             //持续时间(S)
  // int disDepth_ = 0;

DischargeInfo::DischargeInfo(const char* buf, int& index) {
  group_ = buf[index++];
  memcpy(&startTime_, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&stopTime_, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&sustain_, buf + index, sizeof(int));
  index += sizeof(int);
  memcpy(&disDepth_, buf + index, sizeof(int));
  index += sizeof(int);
}

int DischargeInfo::InfoToChar(char* buf) {
  int index = 0;
  buf[index++] = group_;
  memcpy(buf + index, &startTime_, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &stopTime_, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &sustain_, sizeof(int));
  index += sizeof(int);
  memcpy(buf + index, &disDepth_, sizeof(int));
  index += sizeof(int);

  return index;
}

int DischargeInfo::size(){
  return 1 + sizeof(int64_t) + sizeof(int64_t) + sizeof(int) + sizeof(int);
}

// DischargeInfo::~DischargeInfo() {}

std::string DischargeInfo::GetKey(){
  auto key = fmt::format("{0}_{1}", group_, startTime_);
  return key;
}

//start del only start
DischargeManager::DischargeManager() {
  auto& config = ConfigSystem::GetInstance();

  saveInterval_ = config.GetDischargeSaveTime();
  lastSaveTime_ = UtilTime::GetSystemTimeCount();

  //从文件读取实时告警
  OSFile file;
  string recordFile = config.GetDischargeFilePath() + "DischargeData";
  file.OpenNormal(recordFile.c_str(), true);

  if (file.IsOpen() && file.FileSize() > 0) {
    int dataLen = file.FileSize();
    char* buf = new char[dataLen];
    file.Read(buf, dataLen);
    int index = 0;
    while (index < dataLen) {
      auto info = DischargeInfo(buf, index);
      int group = info.group_;
      if(group >= XBAT_MAX_GROUP_NUM){
        continue;
      }
      discharges_[group].push_back(info);
      discharges_[group].sort(sortStartTime);
    }
    delete buf;
  }
  file.Close();  //先关闭，后删除文件。其余地方会根据OSFile 析构自动关闭句柄
  // FileTool::RemoveFile(recordFile.c_str());
  //启动线程
  thread trdWork(&DischargeManager::workLoop, this);
  trdWork.detach();

}

DischargeManager::~DischargeManager() {}

DischargeManager& DischargeManager::GetInstance() {
  static DischargeManager inst;
  return inst;
}

int DischargeManager::dischargeStart( const DischargeInfo& dInfo){
    std::unique_lock<mutex> lk(mtx_);
    return 0;
}

int DischargeManager::dischargeStart( int group, int depth){
  if(group >= XBAT_MAX_GROUP_NUM){
    return -1;
  }
  std::unique_lock<mutex> lk(mtx_);
  discharges_[group].push_back(DischargeInfo(group, UtilTime::GetSystemTimeCount(), 0,depth));
  discharges_[group].sort(sortStartTime);
  lastSaveTime_ = 0;
  return 0;
}

int DischargeManager::dischargeUpdate( int group, int64_t stopT, int depth){
  if(group >= XBAT_MAX_GROUP_NUM){
    return -1;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return -2;
  }

  discharges_[group].back().disDepth_ = depth;
  if(0 != stopT){
    discharges_[group].back().stopTime_ = stopT;
    discharges_[group].back().sustain_ = stopT - discharges_[group].back().startTime_;
  }
  lastSaveTime_ = 0;
  //at(key) return ref
  return 0;
}

bool DischargeManager::hasHalfDischarge(int group){
  if(group >= XBAT_MAX_GROUP_NUM){
    return false;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return false;
  }

  if(0 == discharges_[group].back().stopTime_){
    return true;
  }
  return false;
}


std::list<DischargeInfo> DischargeManager::GetAll(int group){
  std::list<DischargeInfo> ret;
  return ret;
}

std::list<DischargeInfo> DischargeManager::GetDischarge(int group, int size, int num){
  std::list<DischargeInfo> ret;
  if(group >= XBAT_MAX_GROUP_NUM){
    return ret;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return ret;
  }

  int iCount = 0;
  int start = (num - 1) * size;
  int end = num * size;
  for (auto &item : discharges_[group]) {
    iCount++;
    if (iCount <= start || iCount > end) {
      continue;
    }
    ret.push_back(item);
  }
}

std::list<DischargeInfo> DischargeManager::GetHistory(int group, int sTime, int eTime, int size, int num){
  std::list<DischargeInfo> ret;
  std::list<DischargeInfo> store;
  if(group >= XBAT_MAX_GROUP_NUM){
    return ret;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return ret;
  }

  //find time first
  for (auto &item : discharges_[group]) {
      if ((sTime > 0 && item.startTime_ < sTime) ||
          (eTime > 0 && item.stopTime_ > eTime)) {
        continue;
      }
    store.push_back(item);
  }

  int iCount = 0;
  int start = (num - 1) * size;
  int end = num * size;
  for (auto &item : store) {
    iCount++;
    if (iCount <= start || iCount > end) {
      continue;
    }
    ret.push_back(item);
  }
  return ret;
}

json DischargeManager::GetJson(int group, int size, int num, int64_t sTime, int64_t eTime){
  json js;
  json jsList = json::array();
  js["list"] = jsList;
  js["total"] = 0;

  std::list<DischargeInfo> ret;
  if(group >= XBAT_MAX_GROUP_NUM){
    return js;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return js;
  }

  int iCount = 0;
  int index = 0;
  int start = (num - 1) * size;
  int end = num * size;
  for (auto &item : discharges_[group]) {
    if ((sTime > 0 && item.startTime_ < sTime) ||
        (eTime > 0 && item.stopTime_ > eTime)) {
      continue;
    }
    iCount++;
    if (iCount <= start || iCount > end) {
      continue;
    }

    json js;
    js["id"] = index++;
    js["group"] = item.group_;
    js["start_time"] = item.startTime_;
    js["stop_time"] = item.stopTime_;
    js["sustain"] = item.sustain_;
    js["depth"] = item.disDepth_;
    jsList.push_back(js);

  }

  js["list"] = jsList;
  js["total"] = iCount;
  return js;
}

int DischargeManager::DelDischarge(int group, int64_t sTime){  

  if(group >= XBAT_MAX_GROUP_NUM){
    return -1;
  }
  std::unique_lock<mutex> lk(mtx_);
  if(discharges_[group].empty()){
    return -2;
  }

  for(auto iter = discharges_[group].begin(); iter != discharges_[group].end(); iter++){
    if(sTime == iter->startTime_){
      discharges_[group].erase(iter);
      lastSaveTime_ = 0;
      break;
    }
  }
  return 0;
}

void DischargeManager::workLoop() {
  std::this_thread::sleep_for(2000ms);
  while (true) {
    std::this_thread::sleep_for(500ms);
    //定时将告警存储到文件
    if (UtilTime::GetSystemTimeCount() - lastSaveTime_ > saveInterval_) {
      lastSaveTime_ = UtilTime::GetSystemTimeCount();
      char* buf = nullptr;
      int len = 0;
      int dis_count = 0;

      for(int i=0 ; i< XBAT_MAX_GROUP_NUM; i++){
        dis_count += discharges_[i].size();
      }
      buf = new char[DischargeInfo::size() * dis_count + 1];

      for(int i=0 ; i< XBAT_MAX_GROUP_NUM; i++){
        for( auto &item : discharges_[i]){
          len += item.InfoToChar(buf + len);
        }
      }

      auto& cfg = ConfigSystem::GetInstance();
      string file = cfg.GetDischargeFilePath();
      if (!FileTool::PathExists(file.c_str())) {
        FileTool::MakeParentPath(file.c_str());
      }
      if (buf != nullptr) {
        file += "DischargeData";
        fstream out(file, ios::out | ios::binary);
        if (out.is_open()) {
          out.write(buf, len);
          out.close();
        }
        delete buf;
        buf = nullptr;
      }
      len = 0;
    }
  }
}


}  // namespace Xbat