#pragma once

#include <Config.h>
#include <atomic>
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
    int DelTempThreshold();

    int GetRelayConfig();
    int SetRelayConfig(int relay);

    // 继电器循环闪烁配置：on_duration 为 ON 持续时间(秒)，off_duration 为 OFF 持续时间(秒)
    std::tuple<int, int> GetRelayCycleConfig();
    int SetRelayCycleConfig(int on_duration, int off_duration);

    int GetMuteTimestamp();
    int SetMuteTimestamp(int timestamp);

    bool GetRelayMuted();
    int SetRelayMuted(bool muted);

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
    int GetOpLogDays();

    tuple<int, int, int> GetHistoryInfo();//历史记录开关，0关闭 1打开   非放电存储周期，放电存周期
    void SetHistoryInfo(int ch_t, int dis_t, string &pos);
    void SetHistoryPos(string &pos);
    string GetHistoryPos();        //1 flash  2 tf
    bool GetHistoryFlag();
    void SetHistoryFlag(bool flag);
    string GetHistoryFilePath();
    int GetHisStorageTime();
    int GetHisStorageDays();

private:
    ConfigSystem();

    ~ConfigSystem();

    ConfigSystem(const ConfigSystem &) = delete;

    ConfigSystem &operator=(const ConfigSystem &) = delete;
    std::atomic<bool> h_flag = false;
};
}
}
