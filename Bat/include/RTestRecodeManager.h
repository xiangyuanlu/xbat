#pragma once

#include <cinatra/nlohmann_json.hpp>
#include <list>
#include <map>
#include <mutex>
using json = nlohmann::json;

namespace Xbat {


class RTestRecode {
 public:
  RTestRecode(const char* buf, int& index);
  RTestRecode(int group, int64_t startT, int total,int success, int failure):
     group_(group), startTime_(startT), total_(total), success_(success), failure_(failure){};
  ~RTestRecode();
  int InfoToChar(char* buf);
  static int size();

 public:
  int group_;                   //组号
  int64_t startTime_ = 0;       //内阻测试开始时间
  int total_ = 0;               //总模块数
  int success_ = 0;            //成功个数
  int failure_ = 0;            //失败个数
};

class RTestRecodeManager {
 private:
  RTestRecodeManager();
  ~RTestRecodeManager();
  RTestRecodeManager(const RTestRecodeManager&) = delete;
  RTestRecodeManager& operator=(const RTestRecodeManager&) = delete;

 public:
  static RTestRecodeManager& GetInstance();

  int InsertRecord(const RTestRecode &dInfo);
  int DeleteRecord(int group, int64_t startTime);

  void SaveRecord();

  //size page parameters for later use
  std::list<RTestRecode> GetRecord(int group, int size, int page);
  json GetRecordJson(int group, int size, int page);

 private:
  void workLoop();
  std::mutex mtx_;
  std::list<RTestRecode> records_;
  int saveInterval_;  //定时存储数据时间间隔
  int lastSaveTime_;   //上一次存储时间
};

}  // namespace Xbat