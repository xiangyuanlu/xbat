#pragma once

#include <string>
#define XBAT_MAX_GROUP_NUM 16 //从0开始 最大组数量
#define XBAT_MAX_XBUS_NUM 4  //从0开始 最大端口数
#define XBAT_MAX_BAT_NUM 254  //从1开始 单组最大模块数

#define NOT_SUPPORT_DATA_VALUE -9999 //有定义但由于客观原因无法支持的测点
#define INIT_DATA_VALUE -99999 //数据初始值
#define ERROR_DATA_VALUE -99998 //数据采集错误返回值

const std::string N_Modbus_TCP = "Modbus-TCP";
const std::string N_Modbus_RTU = "Modbus-RTU";
const std::string N_Modbus_RTU_S = "Modbus-RTU-S";    //special case, actual_addr = [group addr]
const std::string N_SNMP = "SNMP";
const std::string N_MQTT = "MQTT";