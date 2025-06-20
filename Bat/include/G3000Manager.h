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