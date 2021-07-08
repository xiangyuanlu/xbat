#pragma once

#include <cinatra/nlohmann_json.hpp>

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

    int GetRelayConfig();
    int SetRelayConfig(int relay);

    int GetRelayStatus();
    int SetRelayStatus(int status);

    json GetSystemInfo();

    json GetSystemTimeInfo();
    int SetSystemTime(string time, int time_zone);
    int SetSystemTimeSync(string ip, int autoUpdate, int nowUpdate);

    tuple<float, float, int, int> GetEnvData();

private:
    void OpenDevFile();
    void MeasureT();
    void SyncTime();

private:
    float tempMax_;//环境温度阀值上限
    float tempMin_;//环境温度阀值下限
    int relayConfig_;//继电器关联告警输出配置
    int relayStatus_;//继电器开闭状态

    int fdT1_;
    int fdT2_;

    float valueT1_;//温度值1
    float valueT2_;//温度值2

    int lastSyncTime_;
};

}