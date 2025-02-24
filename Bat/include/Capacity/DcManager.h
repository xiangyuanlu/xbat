#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include "concurrentqueue.h"
#include  "Capacity/CanBus.h"
#include <cmath>
#include <GroupManager.h>
#include "Common.h"

namespace Xbat {

namespace Capacity {

class CanDCDC{
public:
    CanDCDC(uint8_t add,uint16_t type, std::shared_ptr<CanBus> can);
    CanDCDC(const CanDCDC &) = delete;
    CanDCDC &operator=(const CanDCDC &) = delete;
    uint8_t GetAddr(){return address;};
    uint16_t GetType(){return type;};
    float GetTemp(){return temp;};
    float GetVOut(){return v_out;};
    float GetVIn(){return v_in;};
    float GetIOut(){return i_out;};

    DcOpError QueryVersion(bool isSync = true);

    DcOpError SetPowerLimitDefault(float v, bool isSync = true);
    DcOpError SetPowerOffDefault(uint8_t v, bool isSync = true);

    // DcOpError SetCurrentOutDefault(float v, bool isSync = true);
    DcOpError SetCurrentInDefault(float v, bool isSync = true);

    DcOpError QueryVoltageOut(bool isSync = true);
    DcOpError SetVoltageOut(float v, bool isSync = true);
    DcOpError SetVoltageOutDefault(float v, bool isSync = true);
    //放电模块输入电压
    DcOpError QueryVoltageIn(bool isSync = true);
    DcOpError SetVoltageIn(float v, bool isSync = true);
    //放电模块输出电流
    DcOpError QueryCurrentOut(bool isSync = true);
    DcOpError SetCurrentOut(float v, bool isSync = true);
    DcOpError SetCurrentOutDefault(float v, bool isSync = true);

    //放电模块输入电流
    DcOpError QueryCurrentIn(bool isSync = true);
    DcOpError SetCurrentIn(float v, bool isSync = true);

    DcOpError QueryTemp(bool isSync = true);

    DcOpError CloseIn(bool isSync = true);
    DcOpError CloseOut(bool isSync = true);

    DcOpError OpenIn(bool isSync = true);
    DcOpError OpenOut(bool isSync = true);

    DcOpError SwitchRoom(uint8_t v, bool isSync = true);
    uint32_t QueryAlarm(bool isSync = true);
    DcOpError ResetAlarm(uint16_t alarm_type, bool isSync = true);

private:
       std::shared_ptr<CanBus> can_bus_ = nullptr;

    int baud;
    int threshold_v;    //
    int threshold_i;    //current
    int factor;     //电压电流系数
    uint8_t address;    // DCDC address
    uint16_t type; //charge discharge
    char state;     //charge
    bool sw;        //switch
    moodycamel::ConcurrentQueue<int> alarms_;
    float temp;
    bool is_open;
    float v_out;
    float v_in;
    float i_out;
    float i_in;
    //need alarm
};


class DcManager {
public:
    static DcManager &GetInstance();
    void DcDetect();
    void StartDetect();
    void CalcLoop();
    void DischargeStart(float v, float i);
    void DischargeStop(int gno);

    //维持与dc之间的心跳,实际数据要现查,要不断call alarm
    void HeartBeat();
    void HeartBeatFun();

    bool QueryVoltageInCharge();
    bool QueryVoltageOutCharge();
    bool QueryChargeCurrentOut();

    bool QueryVoltageInDischarge();
    bool QueryVoltageOutDischarge();
    bool QueryDischargeCurrentOut();   //0202

    float GetMaxTemp();
    bool QueryTemp(bool isSync = true);

    // bool QueryDischargeTemp(bool isSync = true);
    // bool QueryChargeTemperature(bool isSync = true);

    bool CloseChargeIn(bool isSync = true);
    bool CloseDischargeIn(bool isSync = true);
    bool CloseChargeOut(bool isSync = true);
    bool CloseDischargeOut(bool isSync = true);

    bool OpenChargeIn(bool isSync = true);
    bool OpenDischargeIn(bool isSync = true);
    bool OpenChargeOut(bool isSync = true);
    bool OpenDischargeOut(bool isSync = true);

    bool SetChargeVolOut(float v);
    bool SetChargeVolOutDefault(float v);
    bool SetChargeCurrentOut(float v);
    bool SetChargeCurrentOutDefault(float v);

    bool SetDischargeVolOut(float v);
    bool SetDischargeVolOutDefault(float v);
    bool SetDischargeCurrentOut(float v);
    bool SetDischargeCurrentOutDefault(float v);

    bool InitDc();

    float GetChargeVolIn();
    float GetChargeVolOut();
    float GetChargeCurrentOut();

    float GetDischargeVolIn();
    float GetDischargeVolOut();
    float GetDischargeCurrentOut();   //0202

    bool SwitchRoom(uint8_t v, bool isSync = true);
    tuple<int,int> GetDcCount();
private:
    int group_no;
    float target_stable_i;
    float t_max;        //dc模块最高温
    DcManager();
    ~DcManager();
    DcManager(const DcManager &) = delete;
    DcManager &operator=(const DcManager &) = delete;

    std::mutex mtx_chs_;
    std::mutex mtx_dischs_;
    std::unordered_map<int, shared_ptr<CanDCDC>> charge_dcdcs_;
    std::unordered_map<int, shared_ptr<CanDCDC>> discharge_dcdcs_;
    std::atomic<bool> running_ = true;
    std::vector<std::thread> threads_;
    std::atomic<int> dc_count_ = 0;
    std::atomic<int> ch_count_ = 0;
};
}
}

//模块划分
//can 提供reques 接口 及收发包.返回response
//request 和 response分开
//请求业务由dc实现.
//DcManager 不再看到request,只是获取数据,提供获取数据试图,类似group的概念.
//capmgr 负责核容逻辑管理
//日志要很精准
//类型定义单独抽取出来
//抽取概念.