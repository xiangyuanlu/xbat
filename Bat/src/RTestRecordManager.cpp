#include <RTestRecordManager.h>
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

bool sortStartTime(const RTestRecode& d1,
                   const RTestRecode& d2) {
  return d1.startTime_ > d2.startTime_;
}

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

//group use 1 char
int RTestRecode::size(){
  return 1 + sizeof(int64_t) + sizeof(int) + sizeof(int) + sizeof(int);
}

RTestRecode::~RTestRecode() {}

//start del only start
RTestRecordManager::RTestRecordManager() {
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
      // SPDLOG_ERROR("------ read from file group:{0} total:{1}", info.group_, info.total_);

      int group = info.group_;
      if(group >= XBAT_MAX_GROUP_NUM || group < 0){
        continue;
      }
      records_.push_back(info);
    }
    records_.sort(sortStartTime);
    delete []buf;
  }
  file.Close();  //先关闭，后删除文件。其余地方会根据OSFile 析构自动关闭句柄
  //不能删,删除后重启,就没数据了.
  // FileTool::RemoveFile(recordFile.c_str());
  //启动线程
  thread trdWork(&RTestRecordManager::workLoop, this);
  threads_.push_back(std::move(trdWork));
}

RTestRecordManager::~RTestRecordManager() {
    running_ = false;
    for(auto &item: threads_){
        if(item.joinable()){
            item.join();
        }
    }

    threads_.clear();
    SPDLOG_INFO("G3000Manager exit success");
}

RTestRecordManager& RTestRecordManager::GetInstance() {
  static RTestRecordManager inst;
  return inst;
}

int RTestRecordManager::InsertRecord(const RTestRecode &info){
  std::unique_lock<mutex> lk(mtx_);
  // SPDLOG_ERROR("------> insert group:{0}", info.group_);
  records_.push_back(info);
  //触发落盘
  lastSaveTime_ = 0;
  records_.sort(sortStartTime);
  return 0;
}

int RTestRecordManager::DeleteRecord(int group, int64_t startTime){
  if(group >= XBAT_MAX_GROUP_NUM || group < 0){
    return -1;
  }

  std::unique_lock<mutex> lk(mtx_);
  if(records_.empty()){
    return -2;
  }
  //xbat group begin from 0
  for(auto iter = records_.begin(); iter != records_.end(); iter++){
    if(iter->group_ == group && startTime == iter->startTime_){
      records_.erase(iter);
      lastSaveTime_ = 0;
      break;
    }
  }
  return 0;
}

void RTestRecordManager::SaveRecord(){

}

  //size page parameters for later use
std::list<RTestRecode> RTestRecordManager::GetRecord(int group, int size, int page, int& total){
  std::list<RTestRecode> ret;

  std::unique_lock<mutex> lk(mtx_);
  if(records_.empty()){
    return ret;
  }

  int iCount = 0;
  int start = (page - 1) * size;
  int end = page * size;
  // SPDLOG_ERROR("------> get record rgoup:{0} start:{1} end:{2}", group, start,end);

  for (auto &item : records_) {
    if(item.group_ == group){
      iCount++;
        // SPDLOG_ERROR("------> get record icount:{0}", iCount);
      if (iCount <= start || iCount > end) {
        continue;
      }
      ret.push_back(item);
    }
  }
  total = iCount;
  return ret;
}

json RTestRecordManager::GetJson(int group, int size, int page){
  json js;
  json jsList = json::array();
  js["list"] = jsList;
  js["total"] = 0;

  if(group >= XBAT_MAX_GROUP_NUM || group < 0){
    return js;
  }

  int count = 0;
  int total = 0;
  //xbat group begin from 0, but web begin from 1
  auto records = GetRecord(group, size, page, total);
  // SPDLOG_ERROR("------ get size:{0}", records.size());
  for (auto &item : records) {
    count ++;
    json js;
    js["id"] = count;
    js["group"] = item.group_ + 1;
    js["start_time"] = item.startTime_;
    js["total_module"] = item.total_;
    js["success"] = item.success_;
    js["failure"] = item.failure_;
    jsList.push_back(js);
  }
  js["list"] = jsList;
  js["total"] = total;
  return js;
}

void RTestRecordManager::workLoop() {
  std::this_thread::sleep_for(2000ms);
  while (running_) {
    std::this_thread::sleep_for(500ms);
    //定时将告警存储到文件
    if (UtilTime::GetSystemTimeCount() - lastSaveTime_ > saveInterval_) {
      lastSaveTime_ = UtilTime::GetSystemTimeCount();
      int len = 0;
      int count = records_.size();

      char *buf = new char[RTestRecode::size() * count + 1];
      for( auto &item : records_){
        int next_pos = item.InfoToChar(buf + len);
        len += next_pos;
      }
      // SPDLOG_ERROR("------ write len:{0}", len);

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
        delete []buf;
        buf = nullptr;
      }
      len = 0;
    }
  }
}


}  // namespace Xbat