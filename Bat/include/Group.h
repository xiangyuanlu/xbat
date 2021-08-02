#pragma once

#include <Battery.h>
#include <ConfigGroup.h>
#include <list>
#include <tuple>

namespace Xbat {

enum ChargeStatus {
    GROUP_CHARGE,
    GROUP_DISCHARGE,
    GROUP_FULLCHARGE
};

class Group : public Transfer::Transaction {
public:
    Group(int index);

    ~Group();

    json GetInfo(bool detail = false);//获取组信息，包含模块配置、型号、量程等
    json GetParam();//获取采集参数信息，包含采集周期、充放电阀值等
    json GetThresholdJson();//获取告警阀值信息
    string GetThresholdString();//导出告警阀值信息到文件

    json GetData();//获取概要数据信息
    json GetBatDataDetail(int num, int size, int addr = 0);//获取详细数据信息

    int GetRCollectStatus() { return collectRStatus_; };//获取内阻测试状态

    shared_ptr<Battery> GetBattery(int addr);

    tuple<float, float, int> GetGroupDataValue();
    tuple<int, int> GetDisChargeData();

    int GetBatNum();//获取电池数

    int SetParam(int r_cycle, int r_time);//设置内阻采集周期和时间
    int SetParam(float c_cur, float dc_cur, int c_cycle, int fc_cycle,
            int dc_cycle, int try_cnt);//设置充放电采集周期和判断阀值

    int SetThreshold(Config::GroupThreshold &threshold);//设置告警阀值

    void Start();

    void Stop();

    bool ContainPort(int port);//判断是否有属于指定端口的传感器

    int MeasureAllR(int isAuto = 1);//全部内阻测试 isAuto:1手动测试  2:自动测试

    void workLoop();//线程：
    void AverageCalLoop();//线程：计算均值和组电池、电压等

    tuple<int, int> GetCollectionParam();//获取采集时间，给传感器判断是否需要采集
    int GetRCollectionTime();//获取内阻采集时间，判断是否需要采集内阻

    int Invalidate(int mod);

    int Invalidate() override;

    void InvalidateAll();

    shared_ptr<Sensor> GetSensor(int port, int addr);//获取传感器对象

    void SaveAllBatRValue();

    int SetSleepStatus(int status, bool interrupt = true);

private:
    void InitTelemetry();
    void AddTelemetry();
    void AddTelemetry(int index, string name, string vtype, string unit,
                      function<shared_ptr<Metric>()> getter);
    void AddTelemetry(int index, string name, string vtype, string unit,
                      function<shared_ptr<Metric>()> getter,
                      function<int(string)> setter);
    void CalGroupI();
    void CalGroupV();
    void CalAverage(bool allCal);
    bool CalNextMesTime();
    void CheckAlarmByThreshold();

    bool groupRun_;
    bool calThreadStatus_;
    int groupIndex_;
    int collectTime_;
//    int collectRtime_;//手动采集内阻时间
    int collectRStatus_;//内阻状态（0-未测试，1-手动测试，2-自动测试）
    int sleepStatus_;//休眠状态 0:激活 1:唤醒

    int remainVolume_;//剩余放电容量
    int remainTime_;//剩余放电时间

    float groupIValue_;
    float groupVValue_;
    ChargeStatus chargeStatus_;// 0充电 1放电 2浮充

    std::list<tuple<int, int, weak_ptr<Sensor>>> iSensors_;
    std::list<tuple<int, int, weak_ptr<Sensor>>> vSensors_;

    std::mutex mtxGroupConfig_;//组配置信息锁，确保线程使用相关参数时，不被页面修改影响
    Xbat::Config::GroupInfo groupInfo_;//组信息
    Xbat::Config::GroupParam groupParam_;//组采集参数
    Xbat::Config::GroupThreshold groupThreshold_;//组告警阀值参数

    std::vector<std::shared_ptr<Battery>> batterys_;//电池模块

    std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;//北向测点

    int alarmStatus_[4] = {0}; //告警状态：充电电流过高、放电电流过高、电压不均、内阻不均

    time_t timeInvalid_ = 0;


};
//初始化全部内阻、电流、电压模块，
}