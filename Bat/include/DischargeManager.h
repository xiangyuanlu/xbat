#pragma once

#include <cinatra/nlohmann_json.hpp>
#include <cstddef>
#include <list>
#include <map>
#include <mutex>
#include <string>
using json = nlohmann::json;

namespace Xbat {


class DischargeInfo {
 public:
  DischargeInfo(const char* buf, int& index);
  DischargeInfo(int group, int64_t startT, int64_t stopT,int value):
     group_(group), startTime_(startT), stopTime_(stopT), disDepth_(value){};
  std::string GetKey();
  int InfoToChar(char* buf);
  static int size();
  DischargeInfo(){};
 public:
  int group_;                   //组号
  int64_t startTime_ = 0;       //告警时间
  int64_t stopTime_ = 0;        //恢复时间
  int sustain_ = 0;             //持续时间(S)
  int disDepth_ = 0;            //100 - remainVolume_
};

class DischargeManager {
 private:
  DischargeManager();
  DischargeManager(const DischargeManager&) = delete;
  DischargeManager& operator=(const DischargeManager&) = delete;

 public:
  static DischargeManager& GetInstance();

  int dischargeStart(const DischargeInfo &dInfo);
  int dischargeUpdate(const  DischargeInfo &dInfo);

  int dischargeStart( int group, int depth);
  int dischargeUpdate( int group, int64_t stopT, int depth);
  bool hasHalfDischarge(int group);
  void SaveDischarge();
  int DelDischarge(int group, int64_t sTime);
  void SaveRecord(DischargeInfo &dInfo);
  std::list<DischargeInfo> GetAll(int group);
  std::list<DischargeInfo> GetDischarge(int group, int size, int num);
  std::list<DischargeInfo> GetHistory(int group, int sTime, int eTime, int size, int num);
  json GetJson(int group, int size, int num, int64_t sTime = 0, int64_t eTime = 0);

 private:
  bool TrimRecords();
  bool RewriteRecords(const std::string& file);
  void workLoop();
  std::mutex mtx_;
  std::list<DischargeInfo> discharges_[16];
  std::size_t recordCount_ = 0;
  std::size_t persistedRecordCount_ = 0;
  int saveInterval_;  //定时存储数据时间间隔
  int lastSaveTime_;   //上一次存储时间
};

}  // namespace Xbat
