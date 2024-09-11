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
    string GetAlarmFilePath();
    int SetAlarmLightTime(int time);

    string GetDischargeFilePath();
    int GetDischargeSaveTime();
    string GetRTestRecordFilePath();
    int GetRTestRecordSaveTime();

    string GetCapCheckFilePath();
    string GetOpLogFilePath();

    tuple<int, int, int> GetHistoryInfo();//历史记录开关，0关闭 1打开   非放电存储周期，放电存周期

    string GetHistoryFilePath();
    int GetHisStorageTime();
    int GetHisStorageDays();

private:
    ConfigSystem();

    ~ConfigSystem();

    ConfigSystem(const ConfigSystem &) = delete;

    ConfigSystem &operator=(const ConfigSystem &) = delete;
};
}
}
