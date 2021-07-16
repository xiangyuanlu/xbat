#pragma once

#include <Config.h>

namespace Xbat {
namespace Config {

class ConfigSystem : public Config {
public:
    static ConfigSystem &GetInstance();

public:
    int GetWhiteListNum();

    tuple<string, string> GetWhiteList(int index);

    int AddWhiteList(string start_ip, string end_ip);

    int ModWhiteList(string new_sIp, string new_eIp, string old_sIp, string old_eIp);

    int DelWhiteList(string start_ip, string end_ip);

    int DelAllWhiteList();

    int CheckHostIp(string ip);

    string GetSystemModel();

    string GetSystemVersion();

    tuple<float, float> GetTempThreshold();

    int SetTempThreshold(float t_max, float t_min);

    int GetRelayConfig();

    int SetRelayConfig(int relay);

    int GetAlarmLightTime();
    int GetAlarmSaveTime();

    int SetAlarmLightTime(int time);
private:
    ConfigSystem();

    ~ConfigSystem();

    ConfigSystem(const ConfigSystem &) = delete;

    ConfigSystem &operator=(const ConfigSystem &) = delete;
};
}
}
