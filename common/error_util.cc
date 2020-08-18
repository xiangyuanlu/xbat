#include "error_util.h"

map<E_ALARM_TYPE, string> AlarmString = {
        {ALARM_R_CHANGE_TOO_LARGE, "内阻变化率过大|%"},
        {ALARM_R_EQUILIBRIUM_TOO_LARGE, "内阻均衡度过大|mΩ"},

        {ALARM_V_CHANGE_TOO_LARGE, "电压变化率超限|%"},
        {ALARM_V_FC_TOO_LARGE, "浮充电压过大|V"},
        {ALARM_V_FC_TOO_SMALL, "浮充电压过小|V"},
        {ALARM_V_CHARGE_TOO_LARGE, "充电电压过大|V"},
        {ALARM_V_DISCHARGE_TOO_SMALL, "放电电压过小|V"},
        {ALARM_V_EQUILIBRIUM_TOO_LARGE, "电压均衡度过大|V"},
        {ALARM_V_GROUP_TOO_LARGE, "组电压过大|V"},
        {ALARM_V_GROUP_TOO_SMALL, "组电压过小|V"},

        {ALARM_T_BATTERY_TOO_LARGE, "电池温度过高|℃"},
        {ALARM_T_BATTERY_TOO_SMALL, "电池温度过低|℃"},
        {ALARM_T_ENV_TOO_LARGE, "环境温度过高|℃"},
        {ALARM_T_ENV_TOO_SMALL, "环境温度过低|℃"},

        {ALARM_I_CHANGE_TOO_LARGE, "电流变化率过大"},
        {ALARM_I_CHARGE_TOO_LARGE, "充电电流过大|A"},
        {ALARM_I_DISCHARGE_TOO_LARGE, "放电电流过大|A"},

        {ALARM_BAT_COMMUNICATION_EXCEPTION, "模块通讯异常"},
        {ALARM_BAT_MEASURE_FAIL, "模块与传感器连接故障"},
        {ALARM_PORT_COMMUNICATION_EXCEPTION, "端口通讯异常"},
};


map<E_ERROR, string> ErrorString = {
        {ERROR_NONE, "Succeed"},
        {ERROR_PARAM_ERROR, "Param error"},

        {ERROR_OPEN_FAIL, "Open fail"},
        {ERROR_READ_FAIL, "Read fail"},
        {ERROR_WRITE_FAIL, "Write fail"},
        {ERROR_FILE_NOT_EXIST, "File not exist"},
        {ERROR_FILE_CHECK_FAILED, "File check fail"},

        {ERROR_DB_WRITE_FAIL, "Db write fail"},
        {ERROR_DB_READ_FAIL, "Db read fail"},
        {ERROR_DB_DELETE_FAIL, "Db delete fail"},

        {ERROR_AUTH_FAILED, "登录失败，用户名或密码错误"},
        {ERROR_AUTH_UNAUTHORIZED, "Auth unauthorized"},
        {ERROR_CHANGE_PASSWORD_FAILED, "修改密码失败"},

        {ERROR_CONNECT_TIMEOUT, "Connect Timeout"},
        {ERROR_CONNECT_FAIL, "Connect Fail"},

        {ERROR_NTP_UPDATE_FAIL, "Ntp update fail"},
        {ERROR_NOT_EXIST, "not exist"},
        {ERROR_TIME_LIMIT, "time limit"},
        {ERROR_TIME_OUT, "AutoAddressing timeout"},
        {ERROR_UNKNOWN, "Unknown"},
};


string GetAlarmString(E_ALARM_TYPE eAlarmType) {
    if (AlarmString.find(eAlarmType) != AlarmString.end()) {
        return AlarmString[eAlarmType];
    }
    return "";
}


string GetErrorString(E_ERROR eError) {
    if (ErrorString.find(eError) != ErrorString.end()) {
        return ErrorString[eError];
    }
    return "Unknown";
}