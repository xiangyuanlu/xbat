#pragma once

// #include "SocketCan.h"
#include <condition_variable>
#include <memory>
#include <mutex>
#include <list>
#include <string>

namespace Xbat {
enum ChargeStatus {GROUP_FULLCHARGE, GROUP_CHARGE, GROUP_DISCHARGE, GROUP_OFFLINE, GROUP_R_TEST, CAP_CHECK, CAP_DISCHARGE, CAP_WAIT_CHARGE, CAP_CHARGE};
// enum ChargeStatus { GROUP_CHARGE, GROUP_DISCHARGE, GROUP_FULLCHARGE , GROUP_OFFLINE, GROUP_R_TEST, CAP_CHECK, CAP_DISCHARGE, CAP_WAIT_CHARGE, CAP_CHARGE};
namespace Capacity {

    const uint16_t DC_TYPE[2] = {0x60, 0x64};
    const uint16_t DC_CHARGE_TYPE = 0X64;
    const uint16_t DC_DISCHARGE_TYPE = 0X60;
    //核容需要,阶段分得更细
    enum CapCheckStates {STOP,IDLE, K1K2, D1, CAP_PRE_DISCHARGE,CAP_DISCHARGE, CHARGE_WAIT, CAP_CHARGE , CHARGE_SMALL, CHARGE_CONST_I, CHARGE_CONST_V};
    const std::string CapCheckStatusName[16] = {"核容停止","空闲", "KD测试", "KD测试","核容预放电","核容放电",
    "补充等待","核容充电","涓流充电","恒流充电","恒压充电", "","","","",""};

    struct EnumClassHash{
        template <typename T>
        std::size_t operator()(T t)const{
            return static_cast<std::size_t>(t);
        }
    };

    // enum CapCheckFailed {NO_FAILED, NO_RSP,DIS_TIME_ARRIVE, DIS_VOLUME_ARRIVE,TEMP_OVERFLOW,SELF_CHECK_FAILED,USER_STOP,
    //     EMERGENT_STOP,FRONT_DIS_FAILED, DIS_FAILED, V_THRES_TOUCH, BAT_WEAK, CAP_I_WEAK, POWER_LOSS,LOAD_ILL ,SOUTH_ERROR,
    //     NORTH_ERROR,BAT_V_ILL,V_BOTTOM, BAT_T_ILL ,BAT_R_ILL ,EVN_TEMP_ILL,V_BUS_ILL, I_WAVE, V_GROUP_BOTTOM, XBUS_COMM_ERROR};
    // const std::string CapCheckFailedName[27] = {"-","dc模块通信异常","放电时长达到阈值","放电容量达到阈值","DC模块温度异常","自检失败","手动停止",
    //     "紧急停止", "预放电失败","放电失败","触发用户阈值","电池能量不足","核容电流不足","市电掉电","负载异常","南向通信异常",
    //     "北向通信异常","单体电池电压异常","单体电压达到截止电压", "单体电池温度异常","单体电池内阻异常", "环境温度异常","母线电压异常", "恒流失败", "组电压达到截止电压", "xbus模块通信异常"};

    enum CapCheckFailed {NO_FAILED, NO_RSP,DIS_TIME_ARRIVE, DIS_VOLUME_ARRIVE,TEMP_OVERFLOW,SELF_CHECK_FAILED,USER_STOP,
        EMERGENT_STOP,FRONT_DIS_FAILED, DIS_FAILED, V_THRES_TOUCH, BAT_WEAK, CAP_I_WEAK, POWER_LOSS,LOAD_ILL ,SOUTH_ERROR,
        BAT_V_ILL,V_BOTTOM, BAT_T_ILL ,BAT_R_ILL ,EVN_TEMP_ILL,V_BUS_ILL, I_WAVE, V_GROUP_BOTTOM, XBUS_COMM_ERROR,NORTH_ERROR, KE_STOP, BAT_T_THRES};
    const std::string CapCheckFailedName[32] = {"-","dc模块通信异常","放电时长达到阈值","放电容量达到阈值","DC模块温度异常","自检失败","手动停止",
        "紧急停止", "预放电失败","放电失败","触发用户阈值","电池能量不足","核容电流不足","市电掉电","负载异常","南向通信异常",
        "单体电池电压异常","单体电压达到截止电压", "单体电池温度异常","单体电池内阻异常", "环境温度异常","母线电压异常", "恒流失败", "组电压达到截止电压",
        "xbus模块通信异常", "北向通信异常","远程停止", "单体温度达到截止温度"};


    enum DcOpError {OP_SUCCESS, OP_BUS_NULL, OP_RSP_NULL, OP_TIME_OUT, OP_DATA_ERROR };
    const std::string DcOpErrStr[16] = {"SUCCESS", "BUS_NULL","OP_RSP_NULL", "TIME_OUT", "DATA_ERROR"};


struct StateK1Info{

};

struct StateD1Info{

};

const float FLOAT_MIN = -99999.0;
const float FLOAT_MAX = 99999.0;
const int BAT_INT_MIN = -99999;
const int BAT_INT_MAX = 99999;

struct CapCheckBatInfo{
    float v;
    float t;
    bool alarm_v;
    bool alarm_r;
    bool alarm_t;
    bool alarm_volume;
};
struct CapCheckInfo{
  int group;
  float r_k1 = FLOAT_MIN;
  float i_k1 = FLOAT_MIN;
  float v_d1 = FLOAT_MIN;
  float i_d1 = FLOAT_MIN;
  std::string k1_status;
  std::string k2_k3_status;
  std::string status_str;
  CapCheckStates check_status;
  std::string alarm_k1 = "-";
  std::string alarm_d1 = "-";
  float volume;
  float volume_dis;
  float v_group;
  float i_group;    //AI
  float v_bus;
  float v_bat_min;
  float t_bat_max;
  int64_t time_start = BAT_INT_MIN;
  int64_t time_stop = BAT_INT_MIN;
  float temp_inner = FLOAT_MIN;
  float i_load = FLOAT_MIN; //group 的i电流
  CapCheckFailed check_failed;
  std::string check_failed_str;  //异常终止原因
  int rc_act = 1;
  int alarm_comm = 0;
  int64_t tm_dis = BAT_INT_MIN;
  struct CapCheckBatInfo bat_info[24];
  ChargeStatus charge_status = GROUP_FULLCHARGE;
  int soh;
  float v_bat_stop_min;
};

    // enum SocketCanStatus
    // {
    //     STATUS_OK = 1 << 0,
    //     STATUS_SOCKET_CREATE_ERROR = 1 << 2,
    //     STATUS_INTERFACE_NAME_TO_IDX_ERROR = 1 << 3,
    //     STATUS_MTU_ERROR = 1 << 4, /// maximum transfer unit
    //     STATUS_CANFD_NOT_SUPPORTED = 1 << 5, /// Flexible data-rate is not supported on this interface
    //     STATUS_ENABLE_FD_SUPPORT_ERROR = 1 << 6, /// Error on enabling fexible-data-rate support
    //     STATUS_WRITE_ERROR = 1 << 7,
    //     STATUS_READ_ERROR = 1 << 8,
    //     STATUS_BIND_ERROR = 1 << 9,
    // };
    const int TIMEOUT_2000 = 2000;
    const int TIMEOUT_1000 = 1000;
    const int TIMEOUT_500 = 500;
    const int TIMEOUT_400 = 400;
    const int TIMEOUT_300 = 300;
    const int TIMEOUT_200 = 200;
    // const int TIMEOUT_100 = 100;
    const int TIMEOUT_100 = 350;
    const int TIMEOUT_50 = 50;
    const int TIMEOUT_20 = 20;

    //当前是输入
    const uint16_t CHARGE_DCDC_TYPE = 0X64;
    const uint16_t DISCHARGE_DCDC_TYPE = 0X60;

    const uint8_t CHARGE_DCDC_COUNT = 2;
    const uint8_t DISCHARGE_DCDC_COUNT = 6;

    const uint16_t VT_VERSION = 0x0056;
    const uint16_t VT_SWITCH_IN = 0x0035;
    const uint16_t VT_SWITCH_OUT = 0x0030;
    const uint16_t ALARM_GET = 0x0040;
    const uint16_t ALARM_SET = 0x0031;
    //DCDC VALUE_TYPE
    const uint16_t VT_TEMPERATURE = 0X04;
    // const uint16_t VT_AC_V = 0X05;
    const uint16_t V_IN_GET = 0X05;
    const uint16_t V_OUT_GET = 0X01;
    const uint16_t V_OUT_SET = 0X21;
    const uint16_t I_OUT_SET = 0X22;
    const uint16_t V_OUT_SET_DEFAULT = 0X24;
    const uint16_t I_OUT_SET_DEFAULT = 0X19;
    const uint16_t I_IN_SET_DEFAULT = 0X1A;
    const uint16_t I_IN_SET = 0X1A;
    const uint16_t I_OUT_GET = 0X02;
    const uint16_t POWER_SET_DEFAULT = 0X18;
    const uint16_t POWER_OFF_DEFAULT = 0X2E;




    const uint8_t FRAM_DATA_SIZE = 64;


    struct CheckParam{
        int group = 0;
        float i_discharge = 0.0;
        float vol_discharge = 0.0;
        float v_group_thr = 0.0;
        float v_bat_thr = 0.0;
        float t_bat_thr = 0.0;
        float time_discharge = 0.0;
    };

    struct DebugParam{
        float i_target = 6.0;
        float v_step = 1.0;
    };
    //根据协议填写alarm

class Tool{
    public:
        static float MeasureCurrentAi(int gno);
        static float GetMeasureV();
};

struct EventState {
    int32_t  status;	//当前所处状态 0:恢复,1:产生,2:已确认,3:已受理,4:被cep过滤,5:被告警屏蔽
    int64_t  timestamp;	//告警产生时间戳
    std::string description;	//告警内容
    std::string suggest;	//处理建议
    std::string trigger;	//告警产生者
    std::string value;	    //触发告警的值
    int64_t timestamp_ms;   //毫秒支持
};
struct Event {
    std::string uuid;
    std::string resource_id;
    int32_t type;	//告警类型, 同Value中的status字段
    int32_t level;	//告警等级,紧急,严重,重要,次要,预警 (具体常量 xanole 定义)
    // repeated EventState life_cycle = 6;	//告警生命周期
    std::list<std::shared_ptr<EventState>> life_cycle;
    int32_t system_type;	// 10: CommonThirdParty
    std::string  event_kind; // 告警模型名,告警类型, schema name
    std::string  content; // 告警对应 schema 的内容
};


}
}

//问题逐个解决
//所有的业务都要有接口.
//业务流程要能描述完整,包括返回状态,失败原因,核容记录.
//接口确定后.h和.cpp框架(函数不实现)