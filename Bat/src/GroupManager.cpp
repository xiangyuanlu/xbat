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
      SPDLOG_DEBUG("add group{0}", i);
    } else {
      groups_[i] = nullptr;
    }
  }
  RefreshGroupStartBat();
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
    shared_ptr<Group> gPtr = nullptr;
    {
//      std::unique_lock<mutex> lk(mtxGroups_);
      gPtr = groups_[i];
    }
    if (nullptr != gPtr) {
      auto group_data = gPtr->GetGroupData();
      g_bat = std::get<0>(group_data);
      if (g_bat > 0) {
          gPtr->SetStartBat(cur_bat);
        cur_bat += g_bat;
      }
    }
  }
}

int GroupManager::AddGroup(int groupId) {
  if (groupId < 0 || groupId >= XBAT_MAX_GROUP_NUM) {
    return 1;
  }

  {
//    std::unique_lock<mutex> lk(mtxGroups_);
    if (groups_[groupId] != nullptr) {
      groups_[groupId]->Stop();
      groups_[groupId] = nullptr;
      this_thread::sleep_for(100ms);
    }
    groups_[groupId] = make_shared<Group>(groupId);
    groups_[groupId]->Start();
  }

  RefreshGroupStartBat();
  return 0;
}

int GroupManager::DelGroup(int groupId) {
  if (groupId >= 0 && groupId < XBAT_MAX_GROUP_NUM) {
//    std::unique_lock<mutex> lk(mtxGroups_);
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
//  std::unique_lock<mutex> lk(mtxGroups_);
  if (id >= 0 && id < XBAT_MAX_GROUP_NUM) {
    return groups_[id];
  }
  return nullptr;
}

tuple<float, int> GroupManager::GetRemainVolumeAndTime() {
  float capacity = -9999.0f;
  int iTime = -9999;

  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    shared_ptr<Group> gPtr = nullptr;
    {
//      std::unique_lock<mutex> lk(mtxGroups_);
      gPtr = groups_[i];
    }
    if (gPtr != nullptr) {
      auto data = gPtr->GetGroupData();
      int remainVolume = std::get<4>(data);
      if (remainVolume >= 0 &&
          (capacity < 0 || capacity > remainVolume)) {
        capacity = remainVolume;
      }

      auto status = std::get<3>(data);
      int remainTime = std::get<5>(data);
      if (status == GROUP_DISCHARGE && remainTime >= 0
        && (iTime < 0 || iTime > remainTime)) {
        iTime = remainTime;
      }
    }
  }
  return {capacity, iTime};
}

int GroupManager::GetBatCount() {
  int bat_count = 0;
  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    shared_ptr<Group> gPtr = nullptr;
    {
//      std::unique_lock<mutex> lk(mtxGroups_);
      gPtr = groups_[i];
    }
    if (gPtr != nullptr) {
      auto data = gPtr->GetGroupData();
      bat_count += std::get<0>(data);
    }
  }
    return bat_count;
}

shared_ptr<Battery> GroupManager::FindBatteryByIdx(int batIdx) {
  int curBatIdx = 0;

  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    shared_ptr<Group> gPtr = groups_[i];
//    {
//      std::unique_lock<mutex> lk(mtxGroups_);
//      gPtr = groups_[i];
//    }
    if (gPtr != nullptr) {
      auto groupInfo = gPtr->GetGroupData();
      auto batCount = std::get<0>(groupInfo);
      SPDLOG_DEBUG("find battery index batCount:{0}  curBatIdx:{1}", batCount, curBatIdx);
      // find
      if (batIdx >= curBatIdx && curBatIdx + batCount > batIdx) {
        int batIdxInGroup = batIdx - curBatIdx;
        SPDLOG_DEBUG("find battery in group:{0} batIdxInGroup:{1}", i, batIdxInGroup);
        return gPtr->GetBattery(batIdxInGroup + 1);  // group中的电池编号从1开始
      }
      curBatIdx += batCount;
    }
  }
  return nullptr;
}

void GroupManager::UpdateMetric(int mod) {
  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    shared_ptr<Group> gPtr = nullptr;
    {
//      std::unique_lock<mutex> lk(mtxGroups_);
      gPtr = groups_[i];
    }
    if (gPtr != nullptr) {
      gPtr->Invalidate(mod);
    }
  }
}

int GroupManager::SetSleepStatus(int status, bool isBreak) {
    if (status == 1) { // 设置休眠，先停止采集
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            shared_ptr<Group> gPtr = nullptr;
            {
                gPtr = groups_[i];
            }
            if (gPtr != nullptr) {
                gPtr->SetSleepConfig(status);
            }
        }
    }

    // 广播设置休眠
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
    std::this_thread::sleep_for(3000ms);
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        shared_ptr<Group> gPtr = nullptr;
        {
//      std::unique_lock<mutex> lk(mtxGroups_);
            gPtr = groups_[i];
        }
        if (gPtr != nullptr) {
            rc = gPtr->SetSensorSleepStatus(status, isBreak);
            if (rc != 0) {
                SPDLOG_ERROR("SetSleepStatus {0} error, group:{1} code:{2}", status, i, rc);
                if (isBreak) {
                    break;
                }
            }
        }
    }

    if (status == 0) { // 设置唤醒，最后再启动采集
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            shared_ptr<Group> gPtr = nullptr;
            {
                gPtr = groups_[i];
            }
            if (gPtr != nullptr) {
                gPtr->SetSleepConfig(status);
            }
        }
    }
    return rc;
}

}  // namespace Xbat
