#pragma once
#include "Monitor/Telemetry.h"
#include <cinatra/nlohmann_json.hpp>
#include <thread>
#include <atomic>

using json = nlohmann::json;
using namespace std;

namespace Xbat {

class G3000Manager {
public:
    static G3000Manager &GetInstance();

private:
    G3000Manager();

    ~G3000Manager();

    G3000Manager(const G3000Manager &) = delete;

    G3000Manager &operator=(const G3000Manager &) = delete;

public:
    void workLoop();

    tuple<float , float> GetTempThreshold();
    int SetTempThreshold(float t_max, float t_min);
    int DelTempThreshold();
    int GetTempAlarmStatus(int addr);

    int GetRelayConfig();
    int SetRelayConfig(int relay);

    // 静音继电器告警（告警清除后自动恢复）
    void MuteRelayAlarm(int &pos, int64_t &tl);
    int GetMuteTimestamp();

    // 继电器循环闪烁配置
    std::tuple<int, int> GetRelayCycleConfig();
    int SetRelayCycleConfig(int on_duration, int off_duration);

    int GetRelayStatus();
    int SetRelayStatus(int status);

    json GetSystemInfo();

    json GetSystemTimeInfo();
    int SetSystemTime(string time, int time_zone);
    int SetSystemTimeSync(string ip, int autoUpdate, int nowUpdate);

    tuple<float, float, int> GetEnvData();

    void UpdateMetric(int mod);
    //恢复出厂设置主要与配置相关
    void RestoreFactory();
    //os + sw
    tuple<string , string> GetVersion();
    json GetStorageInfo();
    string StorageFormat();

private:
    void OpenDevFile();
    void MeasureT();
    int SyncTime();

    void InitTelemetry();
    void AddTelemetry(string pid, string id, string name, string vtype, string unit,
            function<shared_ptr<Metric>()> getter);
    void AddTelemetry(string pid, string id, string name, string vtype, string unit,
                                    function<shared_ptr<Metric>()> getter, function<int(string)> setter);
private:
    float tempMax_;//环境温度阀值上限
    float tempMin_;//环境温度阀值下限
    int relayConfig_;//继电器关联告警输出配置
    int relayStatus_;//继电器开闭状态
    int relayOnDuration_;//继电器 ON 持续时间(秒)
    int relayOffDuration_;//继电器 OFF 持续时间(秒)
    std::chrono::time_point<std::chrono::steady_clock> relayCycleStartTime_;//继电器循环计时起点
    bool relayCycleState_;//继电器当前循环状态 true=ON, false=OFF
    std::atomic<bool> relayMuted_ = false;//继电器静音状态
    std::atomic<int> muteTimestamp_ = 0;//静音时的时间戳(秒)
    int64_t relayOffStartTime_ = 0;//进入OFF阶段时的时间戳，用于检测新告警

    int fdT1_;
    int fdT2_;

    float valueT1_;//温度值1
    float valueT2_;//温度值2

    std::chrono::time_point<std::chrono::steady_clock> lastSyncTime_;

    std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;//北向测点

    int valuePushMax_;//周期推送时间
    string fw_version_  = "";
    string os_version_ = "";
    std::atomic<bool> running_ = true;
    std::vector<std::thread> threads_;
};

}