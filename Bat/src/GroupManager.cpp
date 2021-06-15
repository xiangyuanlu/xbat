#include <iostream>
#include <GroupManager.h>
#include <spdlog/spdlog.h>
#include <ConfigGroup.h>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace Xbat::Config;
namespace Xbat {

GroupManager::GroupManager() {
    auto &config = ConfigGroup::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        if (config.GetGroupIndex(i) >= 0) {
            groups_[i] = make_shared<Group>(i);
            groups_[i]->Collection(true);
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

shared_ptr<Group> GroupManager::GetGroup(int id) {
    if (id >= 0 && id < XBAT_MAX_GROUP_NUM) {
        return groups_[id];
    }
    return nullptr;
}
}
