#include <RTestRecodeManager.h>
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


RTestRecode::RTestRecode(const char* buf, int& index) {
  group_ = buf[index++];
  memcpy(&startTime_, buf + index, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(&total_, buf + index, sizeof(int));
  index += sizeof(int);
  memcpy(&success_, buf + index, sizeof(int));
  index += sizeof(int);
  memcpy(&failure_, buf + index, sizeof(int));
  index += sizeof(int);
}

int RTestRecode::InfoToChar(char* buf) {
  int index = 0;
  buf[index++] = group_;
  memcpy(buf + index, &startTime_, sizeof(int64_t));
  index += sizeof(int64_t);
  memcpy(buf + index, &total_, sizeof(int));
  index += sizeof(int);
  memcpy(buf + index, &success_, sizeof(int));
  index += sizeof(int);
  memcpy(buf + index, &failure_, sizeof(int));
  index += sizeof(int);

  return index;
}

int RTestRecode::size(){
  return sizeof(int) + sizeof(int64_t) + sizeof(int) + sizeof(int) + sizeof(int);
}

RTestRecode::~RTestRecode() {}

//start del only start
RTestRecodeManager::RTestRecodeManager() {
  auto& config = ConfigSystem::GetInstance();

  saveInterval_ = config.GetRTestRecordSaveTime();
  lastSaveTime_ = UtilTime::GetSystemTimeCount();

  //从文件读取实时告警
  OSFile file;
  string recordFile = config.GetRTestRecordFilePath() + "RecordData";
  file.OpenNormal(recordFile.c_str(), true);

  if (file.IsOpen() && file.FileSize() > 0) {
    int dataLen = file.FileSize();
    char* buf = new char[dataLen];
    file.Read(buf, dataLen);
    int index = 0;
    while (index < dataLen) {
      auto info = RTestRecode(buf, index);
      int group = info.group_;
      if(group >= XBAT_MAX_GROUP_NUM){
        continue;
      }
      records_.push_back(info);
    }
    delete buf;
  }
  file.Close();  //先关闭，后删除文件。其余地方会根据OSFile 析构自动关闭句柄
  FileTool::RemoveFile(recordFile.c_str());
  //启动线程
  thread trdWork(&RTestRecodeManager::workLoop, this);
  trdWork.detach();

}

RTestRecodeManager::~RTestRecodeManager() {}

RTestRecodeManager& RTestRecodeManager::GetInstance() {
  static RTestRecodeManager inst;
  return inst;
}

int RTestRecodeManager::InsertRecord(const RTestRecode &info){
  std::unique_lock<mutex> lk(mtx_);
  records_.push_back(info);
}

int RTestRecodeManager::DeleteRecord(int group, int64_t startTime){
  if(group >= XBAT_MAX_GROUP_NUM || group < 0){
    return -1;
  }

  std::unique_lock<mutex> lk(mtx_);
  if(records_.empty()){
    return -2;
  }

  for(auto iter = records_.begin(); iter != records_.end(); iter++){
    if(iter->group_ == group && startTime == iter->startTime_){
      records_.erase(iter);
      break;
    }
  }
  return 0;
}

void RTestRecodeManager::SaveRecord(){

}

  //size page parameters for later use
std::list<RTestRecode> RTestRecodeManager::GetRecord(int group, int size, int page){
  std::list<RTestRecode> ret;
  if(group >= XBAT_MAX_GROUP_NUM || group < 0){
    return ret;
  }
  std::unique_lock<mutex> lk(mtx_);

  if(records_.empty()){
    return ret;
  }

  int iCount = 0;
  int start = (page - 1) * size;
  int end = page * size;
  for (auto &item : records_) {
    if(item.group_ == group){
      iCount++;
      if (iCount <= start || iCount > end) {
        continue;
      }
      ret.push_back(item);
    }
  }
  ret;
}

json RTestRecodeManager::GetRecordJson(int group, int size, int page){
  json js;
  json jsList = json::array();
  js["list"] = jsList;
  js["total"] = 0;

  if(group >= XBAT_MAX_GROUP_NUM || group < 0){
    return js;
  }

  int count = 0;
  auto records = GetRecord(group, size, page);
  for (auto &item : records) {
    count ++;
    json js;
    js["id"] = count;
    js["group"] = item.group_;
    js["start_time"] = item.startTime_;
    js["total"] = item.total_;
    js["success"] = item.success_;
    js["failure"] = item.failure_;
    jsList.push_back(js);
  }
  js["list"] = jsList;
  js["total"] = count;
  return js;
}

void RTestRecodeManager::workLoop() {
  std::this_thread::sleep_for(2000ms);
  while (true) {
    std::this_thread::sleep_for(500ms);
    //定时将告警存储到文件
    if (UtilTime::GetSystemTimeCount() - lastSaveTime_ > saveInterval_) {
      lastSaveTime_ = UtilTime::GetSystemTimeCount();
      char* buf = nullptr;
      int len = 0;
      int count = records_.size();

      buf = new char[RTestRecode::size() * count + 1];
      for( auto &item : records_){
        len += item.InfoToChar(buf + len);
      }

      auto& cfg = ConfigSystem::GetInstance();
      string file = cfg.GetRTestRecordFilePath();
      if (!FileTool::PathExists(file.c_str())) {
        FileTool::MakeParentPath(file.c_str());
      }
      if (buf != nullptr) {
        file += "RecordData";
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