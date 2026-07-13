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
      groups_[i]->Start();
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
  float capacity = -99999.0f;//  Xbat::BAT_FLOAT_MIN;
  int iTime = -99999;// Xbat::BAT_INT_MIN;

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
      if ((status == GROUP_DISCHARGE || status == GROUP_CHARGE ||
           status == GROUP_FULLCHARGE) &&
          remainTime >= 0 && (iTime < 0 || iTime > remainTime)) {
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
      // SPDLOG_DEBUG("find battery index batCount:{0}  curBatIdx:{1}", batCount, curBatIdx);
      // find
      if (batIdx >= curBatIdx && curBatIdx + batCount > batIdx) {
        int batIdxInGroup = batIdx - curBatIdx;
        // SPDLOG_DEBUG("find battery in group:{0} batIdxInGroup:{1}", i, batIdxInGroup);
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

int GroupManager::SetSleepStatus(SensorSleepStatus status, bool isRoolback) {
    if (status == SensorSleepStatus::SENSOR_SLEEP) { // 设置休眠，先停止采集
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            if (groups_[i] != nullptr) {
                groups_[i]->SetSleepConfig(status);
            }
        }
    }

    auto setSleepStatus = [&] (SensorSleepStatus s, bool isBreak) {
        XbusManager &xbusManager = XbusManager::GetInstance();

        int rcArr[XBAT_MAX_XBUS_NUM];
        for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
            rcArr[i] = -1;
            auto setSleepThread = [&] (int index) {
                auto xbus = xbusManager.GetXbus(index);
                if (xbus) {
                    rcArr[index] = xbus->SetSleepStatus(s, isBreak);
                    SPDLOG_ERROR("Thread{0} SetSleepStatus rc={1}", index, rcArr[index]);
                } else {
                    rcArr[index] = 0;
                }
            };
            thread th(setSleepThread, i);
            th.detach();
        }

        int port = 0;// 设置失败的模块端口
        int addr = 0;// 设置失败的模块地址
        while (true) {
            this_thread::sleep_for(100ms);
            int cnt = 0;
            for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
                if (rcArr[i] >= 0) {
                    cnt++;
                    if (rcArr[i] > 0 && addr == 0) {
                        port = i;
                        addr = rcArr[i];
                    }
                }
            }
            if (cnt == XBAT_MAX_XBUS_NUM) {
                break;
            }
        }
        if (addr > 0) {
            auto xbus = xbusManager.GetXbus(port);
            if (xbus) {
                int groupId = xbus->GetSensor(addr)->GetGroup();
                auto group = GetGroup(groupId);
                if (group) {
                    int batIndex = group->GetBatteryIndex(port, addr);
                    if (batIndex > 0) {
                        AlarmType alarmType = s == SensorSleepStatus::SENSOR_AWAKEN ? ALARM_SENSOR_AWAKEN_FAIL :ALARM_SENSOR_SLEEP_FAIL;
                        auto alarm = make_shared<AlarmInfo>(port, addr, groupId, batIndex, alarmType, 0);
                        auto& aMng = AlarmManager::GetInstance();
                        aMng.AddAlarm(alarm);
                        aMng.ResAlarm(port, addr, alarmType);
                    }
                }
                SPDLOG_ERROR("Set Sensor Sleep Status error, port:{0}, addr:{1}, group:{2}", port, addr, groupId);
            }
        }
        return addr;
    };

    int addr = setSleepStatus(status, isRoolback);
    SPDLOG_ERROR("SetSleepStatus status={0}", status);
    if (addr > 0 && isRoolback) { //还原设置
        auto s = status == SensorSleepStatus::SENSOR_AWAKEN ? SensorSleepStatus::SENSOR_SLEEP : SensorSleepStatus::SENSOR_AWAKEN;
        setSleepStatus(s, !isRoolback);
        SPDLOG_ERROR("SetSleepStatus status={0}", s);
        if (status == SensorSleepStatus::SENSOR_SLEEP) { // 前面设置了休眠，此处恢复采集
            for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
                if (groups_[i] != nullptr) {
                    groups_[i]->SetSleepConfig(s);
                }
            }
        }
        return addr;
    }

    if (status == SensorSleepStatus::SENSOR_AWAKEN) { // 设置唤醒，最后再启动采集
        for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
            if (groups_[i] != nullptr) {
                groups_[i]->SetSleepConfig(status);
            }
        }
    }
    return 0;
}

}  // namespace Xbat
