#ifndef XBAT_UTILS_H
#define XBAT_UTILS_H
#include <string.h>
#include "typedef.h"
using namespace std;

enum E_ALARM_TYPE {
    //0x00，内阻告警
    ALARM_R_START = 0,//界限
    ALARM_R_CHANGE_TOO_LARGE,
    ALARM_R_EQUILIBRIUM_TOO_LARGE,
    ALARM_R_MAX,//界限

    //0x20 电压告警
    ALARM_V_START = 0x20,//界限
    ALARM_V_CHANGE_TOO_LARGE, //电压
    ALARM_V_FC_TOO_LARGE, //浮充电压过大
    ALARM_V_FC_TOO_SMALL, //浮充电压过小
    ALARM_V_CHARGE_TOO_LARGE, //充电电压过大
    ALARM_V_DISCHARGE_TOO_SMALL, //放电电压过小
    ALARM_V_EQUILIBRIUM_TOO_LARGE,//电压均衡度过大
    ALARM_V_GROUP_TOO_LARGE,//组电压过大
    ALARM_V_GROUP_TOO_SMALL,//组电压过小
    ALARM_V_MAX,//界限

    //0x40 温度告警
    ALARM_T_START = 0x40,//界限
    ALARM_T_BATTERY_TOO_LARGE,
    ALARM_T_BATTERY_TOO_SMALL,
    ALARM_T_MAX,//界限

    //0x60 电流告警
    ALARM_I_START = 0x60,//界限
    ALARM_I_CHANGE_TOO_LARGE,
    ALARM_I_CHARGE_TOO_LARGE,
    ALARM_I_DISCHARGE_TOO_LARGE,
    ALARM_I_MAX,//界限

    /*---以下属于系统类告警----*/
    ALARM_ENV_START = 0x80,//界限
    ALARM_T_ENV_TOO_LARGE,
    ALARM_T_ENV_TOO_SMALL,
    ALARM_BAT_COMMUNICATION_EXCEPTION,
    ALARM_BAT_MEASURE_FAIL,
    ALARM_PORT_COMMUNICATION_EXCEPTION,
    ALARM_ENV_MAX,//界限
};


string GetAlarmString(E_ALARM_TYPE eAlarmType);
string GetErrorString(E_ERROR eError);

#endif