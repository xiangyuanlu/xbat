#include <GroupManager.h>
#include <Transfer/XbusManager.h>
#include <spdlog/spdlog.h>

#include <iostream>
#include <thread>

using namespace Xbat::Config;
namespace Xbat {

GroupManager::GroupManager() {
  auto &config = ConfigGroup::GetInstance();
  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    if (config.GetGroupId(i) >= 0) {
      groups_[i] = make_shared<Group>(i);
      //            groups_[i]->Start();
      SPDLOG_ERROR("add group{0}", i);
    } else {
      groups_[i] = nullptr;
    }
  }
}

GroupManager::~GroupManager() {}

GroupManager &GroupManager::GetInstance() {
  static GroupManager mng;
  return mng;
}
void GroupManager::RefreshGroupStartBat() {
  int cur_bat = 1;
  int g_bat = 0;
  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    if (nullptr != groups_[i]) {
      auto group_data = groups_[i]->GetGroupData();
      g_bat = std::get<0>(group_data);
      if (g_bat > 0) {
        groups_[i]->SetStartBat(cur_bat);
        cur_bat += g_bat;
      }
    }
  }
}

int GroupManager::AddGroup(int groupId) {
  if (groupId < 0 || groupId >= XBAT_MAX_GROUP_NUM) {
    return 1;
  }
  if (groups_[groupId] != nullptr) {
    groups_[groupId]->Stop();
    groups_[groupId] = nullptr;
    this_thread::sleep_for(100ms);
  }
  groups_[groupId] = make_shared<Group>(groupId);
  groups_[groupId]->Start();
  RefreshGroupStartBat();
  return 0;
}

int GroupManager::DelGroup(int groupId) {
  if (groupId >= 0 && groupId < XBAT_MAX_GROUP_NUM) {
    if (groups_[groupId] != nullptr) {
      groups_[groupId]->Stop();
      groups_[groupId] = nullptr;
      auto &config = ConfigGroup::GetInstance();
      config.DelGroup(groupId);
      config.FileChange();
      config.Save();
    }
  }
  RefreshGroupStartBat();
  return 0;
}

shared_ptr<Group> GroupManager::GetGroup(int id) {
  if (id >= 0 && id < XBAT_MAX_GROUP_NUM) {
    return groups_[id];
  }
  return nullptr;
}

shared_ptr<Battery> GroupManager::FindBatteryByIdx(int batIdx) {
  int curBatIdx = 0;

  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    if (groups_[i] != nullptr) {
      auto groupInfo = groups_[i]->GetGroupData();
      auto batCount = std::get<0>(groupInfo);
      SPDLOG_DEBUG("find battery index batCount:{0}  curBatIdx:{1}", batCount, curBatIdx);
      // find
      if (batIdx >= curBatIdx && curBatIdx + batCount >= batIdx) {
        int batIdxInGroup = batIdx - curBatIdx;
        SPDLOG_DEBUG("find battery in group:{0} batIdxInGroup:{1}", i, batIdxInGroup);
        return groups_[i]->GetBattery(batIdxInGroup + 1);  // group中的电池编号从1开始
      }
      curBatIdx += batCount;
    }
  }
  return nullptr;
}

void GroupManager::UpdateMetric(int mod) {
  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    if (groups_[i] != nullptr) {
      groups_[i]->Invalidate(mod);
    }
  }
}

int GroupManager::SetSleepStatus(int status, bool isBreak) {
  XbusManager &xbusManager = XbusManager::GetInstance();
  for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
    auto xbus = xbusManager.GetXbus(i);
    if (xbus) {
      auto sensor = xbus->GetSensor(0);
      if (sensor) {
        sensor->SetSleepStatus(status);
      }
    }
  }
  int rc = 0;
  std::this_thread::sleep_for(1000ms);
  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    if (groups_[i] != nullptr) {
      rc = groups_[i]->SetSleepStatus(status, isBreak);
      if (rc != 0) {
        SPDLOG_ERROR("SetSleepStatus {0} error, group:{1} code:{2}", status, i, rc);
        if (isBreak) {
          break;
        }
      }
    }
  }
  return rc;
}

}  // namespace Xbat
