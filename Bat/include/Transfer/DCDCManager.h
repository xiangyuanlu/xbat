#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include "concurrentqueue.h"
#include <Transfer/Can.h>
#include <queue>
#include <ConfigGpio.h>
#include <cmath>
#include <GroupManager.h>


const int TIMEOUT_500 = 500;
const int TIMEOUT_400 = 400;
const int TIMEOUT_300 = 300;
const int TIMEOUT_200 = 200;
const int TIMEOUT_100 = 100;
const int TIMEOUT_50 = 50;
const int TIMEOUT_20 = 20;

//当前是输入
const uint16_t CHARGE_DCDC_TYPE = 0X64;
const uint16_t DISCHARGE_DCDC_TYPE = 0X60;

const uint8_t CHARGE_DCDC_COUNT = 2;
const uint8_t DISCHARGE_DCDC_COUNT = 6;

const float FLOAT_MAX = 99999.0f;
const float FLOAT_MIN = -99999.0f;

//DCDC VALUE_TYPE
const uint16_t VT_TEMPERATURE = 0X04;
// const uint16_t VT_AC_V = 0X05;
const uint16_t V_IN_GET = 0X05;
const uint16_t V_OUT_GET = 0X01;
const uint16_t V_OUT_SET = 0X21;
const uint16_t I_OUT_SET = 0X22;
const uint16_t I_IN_SET = 0X1A;
const uint16_t I_OUT_GET = 0X02;


using namespace std;
namespace Xbat {

struct DebugParam{
  float i_target = 6.0;
  float v_step = 1.0;

};

struct CheckParam{
  int group = 0;
  float i_discharge = 0.0;
  float vol_discharge = 0.0;
  float v_group_thr = 0.0;
  float v_bat_thr = 0.0;
  float t_bat_thr = 0.0;
  float time_discharge = 0.0;
};

namespace Transfer {

enum CapCheckStatus { FULL_CHARGE, DISCHARGE, CHARGE, CAP_PRE_CHECK, CAP_DISCHARGE, CHARGE_WAIT, CAP_CHARGE };
const string CapCheckStatusName[7] = {"在线浮充","在线放电","在线充电","核容自检","核容放电","补充等待","核容充电"};

enum CapCheckFailedState {NO_FAILED,SELF_FAILED,FRONT_DIS_FAILED, DIS_FAILED, V_THRES_TOUCH, BAT_WEAK, CAP_I_WEAK, POWER_LOSS, XBUS_ERROR };
const string CapCheckFailedName[9] = {"-","自检失败","预放电失败","放电失败","触发用户阈值","电池能量不足","核容电流不足","市电掉电","XBUS通信异常"};

struct CapCheckInfo{
  int group;
  float r_k1;
  float i_k1;
  float v_d1;
  float i_d1;
  string k1_status;
  string k2_k3_status;
  string status;
  CapCheckStatus check_status;
  string alarm_k1;
  string alarm_d1;
  float volume;
  float volume_dis;
  float v_group;
  float i_group;    //AI
  float v_bus;
  float v_bat_min;
  float t_bat_max;
  int64_t time_start;
  int64_t time_stop;
  float temp_inner;
  float i_load; //group 的i电流
  CapCheckFailedState check_failed;
  string check_failed_str;  //异常终止原因
};

class CanDCDC{
public:
    CanDCDC(uint8_t add,uint16_t type);
    CanDCDC(const CanDCDC &) = delete;
    CanDCDC &operator=(const CanDCDC &) = delete;
    uint8_t GetAddr(){return address;};
    uint16_t GetType(){return type;};
    float GetTemp(){return temperature;};
    void SetTemp(float temp){temperature=temp;};
    float GetVOut(){return v_out;};
    void SetVOut(float v){ v_out = v;};
    float GetVIn(){return v_in;};
    void SetVIn(float v){ v_in = v;};  
    bool GetOpen(){return is_open;};

    bool SetOpen(bool open){is_open=open;};
    void SetIOut(float v){ i_out = v;};
    float GetIOut(){return i_out;};
private:
    int baud;
    int threshold_v;    //
    int threshold_i;    //current
    int factor;     //电压电流系数
    uint8_t address;    // DCDC address
    uint16_t type; //charge discharge
    char state;     //charge
    bool sw;        //switch
    moodycamel::ConcurrentQueue<int> alarms_;
    float temperature;
    bool is_open;
    float v_out;
    float v_in;
    float i_out;
    float i_in;
    //need alarm
};


class DCDCManager {
public:
    static DCDCManager &GetInstance();
    int CanDetect();
    void StartDetect();
    void DischargeStart(float v, float i);
    void DischargeStop(int gno);
    void SendLoop();
    void RecvLoop();
    void ProcessRsp();
    //持续发送监测数据包
    void WorkLoop();

//                    读      写
//充电模块输入电压      05      X()
//充电模块输出电压      01      0021
//充电模块输入电流      00D0    x (放电时读AI)
//充电模块输出电流      0002    0x0022
//放电模块的寄存器一样
//放电时,设输出电压(读电压+1),限输出电流(用户设的参数), 读AI电流,保证Ai1电流恒定为用户设的值(调输出电流) 精度 0.5%
//交流 = 输入

    //业务代码
    void QueryBusVolDischarge(bool isSync = true);
    //充电模块输入电压

    //放电模块输出电压
    std::shared_ptr<CanFrame> QueryVoltageOutDischarge(bool isSync = true);
    std::shared_ptr<CanFrame> SetVoltageOutDischarge(float v, bool isSync = true);
    //放电模块输入电压
    std::shared_ptr<CanFrame> QueryVoltageInDischarge(bool isSync = true);
    std::shared_ptr<CanFrame> SetVoltageInDischarge(float v, bool isSync = true);
    //放电模块输出电流
    std::shared_ptr<CanFrame> QueryCurrentOutDischarge(bool isSync = true);
    std::shared_ptr<CanFrame> SetCurrentOutDischarge(float v, bool isSync = true);
    //放电模块输入电流
    std::shared_ptr<CanFrame> QueryCurrentInDischarge(bool isSync = true);
    std::shared_ptr<CanFrame> SetCurrentInDischarge(float v, bool isSync = true);
    //00004

    //充电模块输出电压
    std::shared_ptr<CanFrame> QueryVoltageOutCharge(bool isSync = true);
    std::shared_ptr<CanFrame> SetVoltageOutCharge(float v, bool isSync = true);
    //充电模块输入电压
    std::shared_ptr<CanFrame> QueryVoltageInCharge(bool isSync = true);
    std::shared_ptr<CanFrame> SetVoltageInCharge(float v, bool isSync = true);
    //充电模块输出电流
    std::shared_ptr<CanFrame> QueryCurrentOutCharge(bool isSync = true);
    std::shared_ptr<CanFrame> SetCurrentOutCharge(float v, bool isSync = true);
    //充电模块输入电流
    std::shared_ptr<CanFrame> QueryCurrentInCharge(bool isSync = true);
    std::shared_ptr<CanFrame> SetCurrentInCharge(float v, bool isSync = true);

    std::shared_ptr<CanFrame> QueryDischargeTemperature(bool isSync = true);
    std::shared_ptr<CanFrame> QueryChargeTemperature(bool isSync = true);

    std::shared_ptr<CanFrame> CloseChargeDCDC(bool isSync = true);
    std::shared_ptr<CanFrame> CloseDischargeDCDC(bool isSync = true);
    std::shared_ptr<CanFrame> OpenChargeDCDC(bool isSync = true);
    std::shared_ptr<CanFrame> OpenDischargeDCDC(bool isSync = true);

    std::shared_ptr<CanFrame> QueryAlarmDCDC(bool isSync = true);

    std::shared_ptr<CanFrame> QuerySync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen);
    std::shared_ptr<CanFrame> QueryAsync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen);
    //1 m_k1k2  电流 = 0  dc 输入电压为47.8  温度 36.8
    //2 m_d1    电流  6   dc 输入电压为47.8  温度 36.8
    //3 front   电流 = 6  dc 输入电压为47.8  温度 36.8
    //3 dis     电流 = 6  dc 输入电压为47.8  温度 36.8
    void RoomSwitch(uint8_t v, bool isSync = true);

    void SaveReq(shared_ptr<CanFrame> req);
    shared_ptr<CanFrame> GetReq(uint64_t pair_id);
    void RmReq(uint64_t pair_id);
    void AddDcdc(uint8_t add, uint16_t type);
    shared_ptr<CanDCDC> GetDcdc(uint8_t add, uint16_t type);

    float MeasureCurrentAi(int gno);
    //获取装置最高温度
    float GetTempMax();
    float GetVoltageInCharge();
    float GetCurrentAi(){return current_ai;};
    float GetIDischarge();

    void ClearDcdc(int gno);
    bool FirstCheck(int gno);
    void MeasureK1K2(int gno);
    void MeasureD1(int gno);
    void DischargeFront(int gno);
    void DischargeFormal(int gno);
    void MeasureDcdcAlarm(int gno);

    string GetAlarmD1(int gno);
    string GetAlarmK1(int gno);
    string GetAlarmFrontDischarge(int gno);
    bool GetReqError(int gno){return req_error_happen;};
    bool GetRspError(int gno){return rsp_error_happen;};
    void ResetCheckInfo(int gno);

    void CycleRefresh();
    void StatusCheck();      //异常检测cap_check_failed
    void StableI();
    void SetTargetStableI(float t){target_stable_i = t;};
    void SetGroupNo(float gno){group_no = gno;};
    int GetGroupNo(){return group_no;};

    void SetDebugParam( const DebugParam &param);
    CapCheckInfo GetCheckInfo(int gno);
    bool HasDcdcDev();
    int SetParam(const CheckParam& param);
    CheckParam GetParam(int gno);

private:
    int group_no;
    float target_stable_i;
    DCDCManager();

    ~DCDCManager();

    DCDCManager(const DCDCManager &) = delete;

    DCDCManager &operator=(const DCDCManager &) = delete;
    shared_ptr<Util::SocketCan> socket_can_ = nullptr;

    std::mutex mtx_chs_;
    std::mutex mtx_dischs_;
    std::unordered_map<int, shared_ptr<CanDCDC>> charge_dcdcs_;
    std::unordered_map<int, shared_ptr<CanDCDC>> discharge_dcdcs_;

    std::mutex mtxReqs_;
    std::unordered_map<uint64_t, shared_ptr<CanFrame>> req_frames_;
    moodycamel::ConcurrentQueue<shared_ptr<CanFrame>> rsp_frm_que_;
    uint16_t dcdc_type[2] = {0x60, 0x64};

    std::mutex mutex_low;
    std::queue<std::weak_ptr<CanFrame>> prio_low;
    std::mutex mutex_hig;
    std::queue<std::weak_ptr<CanFrame>> prio_hig;

    float current_ai;
    string d1_alarm = "";
    string k1_alarm = "";
    string alarm_front_dis = "";
    bool req_error_happen = false;
    bool rsp_error_happen = false;
    DebugParam debug_param;
    CapCheckInfo cap_check_info;
    CapCheckFailedState cap_check_failed;
    CheckParam check_param[2];
};
}
}

//模块划分
//can 提供reques 接口 及收发包.返回response
//request 和 response分开
//请求业务由dc实现.
//dcdcmanager 不再看到request,只是获取数据,提供获取数据试图,类似group的概念.
//capmgr 负责核容逻辑管理
//日志要很精准
//类型定义单独抽取出来
//抽取概念.