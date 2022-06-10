#pragma once

#include <Group.h>
#include <XbatDefine.h>

#include <cinatra/nlohmann_json.hpp>

using json = nlohmann::json;
using namespace std;

namespace Xbat {

class GroupManager {
 public:
  static GroupManager &GetInstance();

 private:
  GroupManager();

  ~GroupManager();

  GroupManager(const GroupManager &) = delete;

  GroupManager &operator=(const GroupManager &) = delete;

 public:
  int SetSleepStatus(SensorSleepStatus status, bool isBreak);
  //每组有起始电池号，该函数用于刷新起始电池号
  void RefreshGroupStartBat();
  int AddGroup(int groupId);

  int DelGroup(int groupId);

  tuple<float, int> GetRemainVolumeAndTime();
  int GetBatCount();

  shared_ptr<Group> GetGroup(int id);
  //从modbus地址找到该寄存器对应电池，所属的组。
  shared_ptr<Battery> FindBatteryByIdx(int batIndex);

  void UpdateMetric(int mod);

private:
  shared_ptr<Group> groups_[XBAT_MAX_GROUP_NUM];
//  mutex mtxGroups_;
};
}  // namespace Xbat
//初始化流程：从配置文件中读取组的配置信息，创建组对象
