#include <G3000Manager.h>
#include <iostream>
#include <spdlog/spdlog.h>
#include <thread>
#include <ConfigSystem.h>
#include <ConfigTime.h>
#include <UtilTime.h>
#include "../../Version/version.h"

using namespace Xbat::Config;
namespace Xbat {

G3000Manager::G3000Manager() {
    auto &config = ConfigSystem::GetInstance();
    auto temp = config.GetTempThreshold();
    tempMax_ = std::get<0>(temp);
    tempMin_ = std::get<1>(temp);
    relayConfig_ = config.GetRelayConfig();
//TODO 获取时间配置，查看是否需要在线程中执行时间同步任务
}

G3000Manager::~G3000Manager() {}

G3000Manager &G3000Manager::GetInstance() {
    static G3000Manager mng;
    return mng;
}

tuple<float , float> G3000Manager::GetTempThreshold() {
    return {tempMax_, tempMin_};
}

int G3000Manager::SetTempThreshold(float t_max, float t_min) {
    tempMax_ = t_max;
    tempMin_ = t_min;
    auto &config = ConfigSystem::GetInstance();
    config.SetTempThreshold(tempMax_, tempMin_);
    config.FileChange();
    config.Save();
    return 0;
}

int G3000Manager::GetRelayConfig() {
    return relayConfig_;
}

int G3000Manager::SetRelayConfig(int relay) {
    relayConfig_ = relay;
    auto &config = ConfigSystem::GetInstance();
    config.SetRelayConfig(relayConfig_);
    config.FileChange();
    config.Save();
    return 0;
}


json G3000Manager::GetSystemInfo() {
    json js;
    auto& sConfig = ConfigSystem::GetInstance();
    js["model"] = sConfig.GetSystemModel();
    js["fw_version"] = sConfig.GetSystemVersion();
    js["sys_version"] = tag_name;
    js["time"] = Util::UtilTime::GetSystemTime();
    return js;
}

json G3000Manager::GetSystemTimeInfo() {
    json js;
    auto& tConfig = ConfigTime::GetInstance();
    js["current_time"] = Util::UtilTime::GetSystemTime();
    js["time_zone"] = tConfig.GetTimeZone();
    auto data = tConfig.GetTimeSyncInfo();
    js["time_server"] = std::get<0>(data);
    js["last_update_time"] = std::get<1>(data);
    js["update_status"] = std::get<2>(data);
    js["auto_update"] = std::get<3>(data);
    return js;
}

int G3000Manager::SetSystemTime(string time, int time_zone) {
    return 0;
}
}

