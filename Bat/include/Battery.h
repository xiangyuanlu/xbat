#pragma once

#include <Transfer/Sensor.h>
#include "Monitor/Telemetry.h"

#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

namespace Xbat {
class Battery : public Transfer::Transaction {
    friend class Group;
public:
    Battery(int port, int group, int addr, int batIndex, float fR,
            float fR_base, int pushTime, float allVolume, int allTime);
    ~Battery();

    json GetInfo();
    void Start();
    void Stop();
//    int GetPort();
//    int GetAddr();

    int Invalidate(int mod) override;

    tuple<float, float, float, int, int, bool> GetMeasureData();
//    tuple<float , float , float > GetCalData();
    tuple<float , int , int > GetRemainData();

//    int UpdateVAvg(float v);
//    int UpdateRAvg(float r);

    shared_ptr<Sensor> GetSensor();

//    tuple<float, int> GetDischargeInfo();

//    void SetDischargeInfo();
private:
    void InitTelemetry();
    void AddTelemetry(string pid, string id, string name, string vtype, string unit,
            function<shared_ptr<Metric>()> getter);

protected:
    int batIndex_;//蓄电池组内索引
    int port_;//xbus端口号
    int group_;//组号
    int addr_;//模块地址

    float vValue_;//电压
    float rValue_;//内阻
    float tValue_;//温度

    float fRBase_;//内阻基准值
    float vEquilibrium_;//电压均衡度
    float rEquilibrium_;//内阻均衡度
    float rRate_;//内阻变化率

    int lastMeasureTime_;//上次数据采集时间（电压、温度）

    float remainVolume_;//剩余放电容量
    int remainTime_;//剩余放电时间
    int soh_;//健康度
    float allDischargeVolume_;//可放电容量(Ah)
    int allDischargeTime_;//可放电时间

private:

    weak_ptr<Sensor> sensor_;//模块对象

    int lastMeasureRTime_;//上次内阻采集时间
    bool rValueUpdate_;//内阻值更新标识（内阻值是否更新）

    std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;//北向测点

    int valuePushMax_;//周期推送时间

};
}


