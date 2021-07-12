#include <iostream>
#include <GroupManager.h>
#include <spdlog/spdlog.h>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace Xbat::Config;
namespace Xbat {

GroupManager::GroupManager() {
    auto &config = ConfigGroup::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        if (config.GetGroupId(i) >= 0) {
            groups_[i] = make_shared<Group>(i);
            groups_[i]->Start();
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

int GroupManager::AddGroup(int groupId) {
    if (groupId < 0 || groupId >= XBAT_MAX_GROUP_NUM) {
        return 1;
    }
    if ( groups_[groupId] != nullptr) {
        groups_[groupId]->Stop();
        groups_[groupId] = nullptr;
    }
    groups_[groupId] = make_shared<Group>(groupId);
    groups_[groupId]->Start();
    return 0;
}


int GroupManager::DelGroup(int groupId) {
    if (groupId >= 0 && groupId < XBAT_MAX_GROUP_NUM) {
        if (groups_[groupId] != nullptr) {
            groups_[groupId]->Stop();
            groups_[groupId] = nullptr;
            ConfigGroup::GetInstance().DelGroup(groupId);
        }
    }
    return 0;
}


shared_ptr<Group> GroupManager::GetGroup(int id) {
    if (id >= 0 && id < XBAT_MAX_GROUP_NUM) {
        return groups_[id];
    }
    return nullptr;
}

//int GroupManager::GetGroupBySensor(int port, int addr) {
//    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
//        if (groups_[i] != nullptr && groups_[i]->ContainSensor(port, addr)) {
//            return i;
//        }
//    }
//    return -1;
//}

}
