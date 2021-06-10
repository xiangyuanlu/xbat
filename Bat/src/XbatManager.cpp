
#include <XbatManager.h>
#include <spdlog/spdlog.h>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"


XbatManager::XbatManager() {
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        xbus_[i] = make_shared<Xbus>();
    }

}

XbatManager::~XbatManager() {}

XbatManager& XbatManager::GetInstance() {
    static XbatManager mng;
    return mng;
}

shared_ptr<Xbus> XbatManager::getXbus(int id) {
    if (id >=0 && id < XBAT_MAX_XBUS_NUM) {
        return xbus_[id];
    }
    return nullptr;
}
