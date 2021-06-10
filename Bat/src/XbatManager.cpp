
#include <XbatManager.h>
#include <spdlog/spdlog.h>
#include <thread>

#include "spdlog/fmt/bin_to_hex.h"


XbatManager::XbatManager() {
    //read config file init groups and xbus and sensor
}

XbatManager::~XbatManager() {}

XbatManager& XbatManager::GetInstance() {
    static XbatManager mng;
    return mng;
}

