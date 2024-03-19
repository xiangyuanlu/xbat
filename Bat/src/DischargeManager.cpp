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

DischargeInfo::DischargeInfo(const char* buf, int& index) {
  // port_ = buf[index++];
  group_ = buf[index++];
  unsigned char c1 = (unsigned)(buf[index++]);
  unsigned char c2 = (unsigned)(buf[index++]);
  // addr_ = (c2 << 8) | c1;
  // sIndex_ = buf[index++];
  // alarmType_ = (AlarmType)buf[index++];

  // memcpy(&alarmTime_, buf + index, sizeof(int));
  // index += sizeof(int);

  // memcpy(&restoreTime_, buf + index, sizeof(int));
  // index += sizeof(int);

  // memcpy(&alarmValue_, buf + index, sizeof(float));
  // index += sizeof(float);
}


DischargeInfo::~DischargeInfo() {}


//start del only start
DischargeManager::DischargeManager() {
  auto& config = ConfigSystem::GetInstance();

  saveInterval_ = config.GetAlarmSaveTime();
  lastSaveTime_ = UtilTime::GetSystemTimeCount();

  //从文件读取实时告警
  OSFile file;
  string realAlarmFile = config.GetAlarmFilePath() + "/RealAlarmData";
  file.OpenNormal(realAlarmFile.c_str(), false);
  // if (file.IsOpen() && file.FileSize() > 0) {
  //   int dataLen = file.FileSize();
  //   char* buf = new char[dataLen];
  //   file.Read(buf, dataLen);
  //   int index = 0;
  //   while (index < dataLen) {
  //     auto alarm = make_shared<AlarmInfo>(buf, index);
  //     if (alarm->restoreTime_ > 0) {
  //       historyAlarmList_.push_back(alarm);
  //     } else {
  //       realAlarmList_.push_back(alarm);
  //     }
  //   }
  //   delete buf;
  // }
  file.Close();  //先关闭，后删除文件。其余地方会根据OSFile 析构自动关闭句柄
  FileTool::RemoveFile(realAlarmFile.c_str());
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
  if(group >= GROUP_MAX){
    return -1;
  }
  DischargeInfo(group, UtilTime::GetSystemTimeCount(), 0,depth);
  std::unique_lock<mutex> lk(mtx_);

  discharges_[group].sort(sortStartTime);
  return 0;
}

int DischargeManager::dischargeUpdate( int group, int64_t stopT, float depth){
  std::unique_lock<mutex> lk(mtx_);
  //at(key) return ref
  return 0;
}

bool DischargeManager::hasHalfDischarge(int group){
  return true;
}

void DischargeManager::SaveDischarge(){

}

void DischargeManager::workLoop() {
  std::this_thread::sleep_for(2000ms);
  while (true) {
    std::this_thread::sleep_for(500ms);


  }
}

}  // namespace Xbat