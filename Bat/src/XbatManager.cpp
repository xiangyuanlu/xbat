#include <iostream>
#include <XbatManager.h>
#include <spdlog/spdlog.h>
#include <ConfigGroup.h>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"

using namespace Xbat::Config;
namespace Xbat {

XbatManager::XbatManager() {
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        xbus_[i] = make_shared<Xbus>(i);
    }

    auto &config = ConfigGroup::GetInstance();
    for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
        if (config.GetGroupIndex(i) >= 0) {
            groups_[i] = make_shared<Group>(i);
        } else {
            groups_[i] = nullptr;
        }
    }
}

XbatManager::~XbatManager() {}

XbatManager &XbatManager::GetInstance() {
    static XbatManager mng;
    return mng;
}

shared_ptr<Xbus> XbatManager::GetXbus(int id) {
    if (id >= 0 && id < XBAT_MAX_XBUS_NUM) {
        return xbus_[id];
    }
    return nullptr;
}

shared_ptr<Group> XbatManager::GetGroup(int id) {
    if (id >= 0 && id < XBAT_MAX_GROUP_NUM) {
        return groups_[id];
    }
    return nullptr;
}
}
