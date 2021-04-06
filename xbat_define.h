#ifndef XBAT_DEFINE_H
#define XBAT_DEFINE_H
#include <vector>
#include <map>

#include "lib/log/log.h"

#include "common/typedef.h"
#include "common/string_util.h"
#include "common/shell_util.h"
#include "common/file_util.h"
#include "common/time_util.h"
#include "common/json/CJsonObject.h"
#include "common/algorithm.h"

using namespace std;
using namespace  xbrother;
/*本模块中缩写含义：
 * R: Resistance 内阻
 * V: Voltage 电压
 * T: Temperature 温度
 * I: Current 电流
 * Cal: 校准
 * FC: floating charge 浮充
 * EC: Equal charge 均充
 * */

#define COM_RECV_LEN_MAX 1000
#define XBUS_WAIT_TIMEOUT 350 //350ms
#define XBUS_MAX_GROUP_NUM 16 //从0开始
#define XBUS_MAX_COM_NUM 4  //从0开始
#define XBUS_MAX_BAT_INDEX   254//组最大限制修改(依据告警模块编号最大值放宽，无法再修改)

#define ERROR_DATA_VALUE -99998 //数据采集错误返回值

#define R_ADDR_MAX 0x200
#define R_COUNT_MAX 0x200
#define I_COUNT_MAX 0x10
#define I_ADDR_MAX 0x8010

#define R_TEST_MAX_TIME 120 //内阻测试间隔要求在3min以上，此处给予200s

#define SOC_FILE_PATH "/xbrother/app/xbat/config/groupDisChargeParam"

//北向协议类型
//定义resource id的类型，用於定義內部的測點
enum E_RESOURCE_XBM_TYPE {//网关本机参数
    Res_XBM_Capacity = 1,//电池容量（%）
    Res_XBM_RemainingTime,//剩余时间
    Res_XBM_TesterFault,//电池巡检仪故障正常=0，故障=1
    Res_XBM_Time,//系统时间
    Res_XBM_Communication,//系统通讯状态
    Res_XBM_Alarm,//系统告警状态
    Res_XBM_TimeStamp,//系统时间戳
    Res_XBM_RelayState,//继电器状态
    Res_XBM_Temp1,//环境温度1
    Res_XBM_Temp2,//环境温度2
};
//各组及节电池
enum E_RESOURCE_BAT_TYPE {
    Res_Group_Index = 0,
    Res_Group_V = 1,
    Res_Group_I,
    Res_Group_ChargeCurrentH,
    Res_Group_DischargeCurrentH,
    Res_Group_BreakerStatus,
    Res_Group_PositiveFuseStatus,
    Res_Group_NegativeFuseStatus,
    Res_Group_VoltUneven,
    Res_Group_ResistanceUneven,
    Res_Group_R_Count,//组下内阻模块数量，为0代表没有这个组
    Res_Group_Capacity,//电池容量（%）
    Res_Group_RemainingTime,//剩余时间
    Res_Single_BAT_V = 100,
    Res_Single_BAT_R = 101,
    Res_Single_BAT_T = 102,
};

enum E_NORTH_COMMUNICATE {
    NORTH_COMMUNICATE_TCP = 0,
    NORTH_COMMUNICATE_RTU = 1,
};

enum E_NORTH_PROTOCOL {
    NORTH_PROTOCOL_NONE = 0,
    NORTH_PROTOCOL_MODBUS_TCP,
    NORTH_PROTOCOL_MODBUS_RTU,
    NORTH_PROTOCOL_SNMP,
};

enum E_SNMP_VER {
    SNMP_VER_1 = 0,
    SNMP_VER_2C = 1,
    SNMP_VER_3 = 3,
    SNMP_VER_NULL
};

enum E_CHARGE_STATUS {
    BAT_STATUS_CHARGE_JC,//均充
    BAT_STATUS_DISCHARGE,//放电
    BAT_STATUS_CHARGE_FC//浮充
};

enum E_SENSOR_STATUS {
    SENSOR_FREE = 0,
    SENSOR_USED
};

enum E_R_TEST_TYPE {
    TEST_R_V = 0,
    TEST_R_R,
    TEST_R_T,
    TEST_R_RESTORE,//恢复出厂设置
};

enum E_I_TEST_TYPE {
    TEST_I_ZERO = 0,//零点校验
    TEST_I_TWICE, //二次校验
    TEST_I_RESTORE,//恢复出厂设置
};

enum E_TABLE_TYPE {
    TABLE_AlarmHistory,
    TABLE_Alarming,
    TABLE_GroupInfo,
    TABLE_GroupParam,
    TABLE_PortRInfo,
    TABLE_PortIInfo,
    TABLE_Threshold,
    TABLE_ThresholdEnv,
    TABLE_System,
    TABLE_XbusInfo,
    TABLE_WhiteList,

    TABLE_NorthSnmp,
    TABLE_NorthModbusTcp,
    TABLE_NorthModbusRtu,
    TABLE_NorthInterface,
    TABLE_RModInfo,
    TABLE_APP_MAX
};

enum E_SENSOR_TYPE {
    SENSOR_R,
    SENSOR_I,
    SENSOR_V
};

enum E_PORT_ADDRESS_STATUS {
    PORT_ADDRESS_NONE = 0,
    PORT_ADDRESSING,
    PORT_ADDRESSED_FAIL,
    PORT_ADDRESSED,
    PORT_ADDRESSED_OK,
};

enum E_PORT_STATUS {
    PORT_FREE = 0,
    PORT_BUSY,
};

//xbus组合
enum E_XBUS_COMBINE_TYPE {
    XBUS1 = 0x1,
    XBUS2 = 0x2,
    XBUS2_1 = 0x3,
    XBUS3 = 0x4,
    XBUS3_1 = 0x5,
    XBUS3_2 = 0x6,
    XBUS3_2_1 = 0x7,
    XBUS4 = 0x8,
    XBUS4_1 = 0x9,
    XBUS4_2 = 0xA,
    XBUS4_2_1 = 0xB,
    XBUS4_3 = 0xC,
    XBUS4_3_1 = 0xD,
    XBUS4_3_2 = 0xE,
    XBUS4_3_2_1 = 0xF,
};

enum E_DB_TYPE {
    DB_CONFIG,
    DB_DATA,
    DB_MAX_NUM
};

enum E_TIME_UNIT {
    TIME_S = 1,
    TIME_M = 60,
    TIME_H = 3600
};

//阈值 数据结构
struct T_Threshold {
    int iGroupIndex;
    float fVGroupMax;//组电压上限
    float fVGroupMin;//组电压下限
    float fVFcMax;//浮充电压上限
    float fVFcMin;//浮充电压下限
    float fVChargeMax;//充电电压上限
    float fVDischargeMin;//放电电压下限
    float fVEquilibriumMax;//电压均衡度门限
    float fTMax;//温度上限
    float fTMin;//温度下限
    float fIChargeMax;//充电电流上限
    float fIDischargeMax;//放电电流上限
    float fRChangeMax;//电阻变化率上限
    float fREquilibriumMax;//内阻均衡度上限
};

struct T_ThresholdEnv {
    float fTEnvMin;//环境温度下限
    bool bTEnvMin;//环境温度下限是否为null
    float fTEnvMax;//环境温度上限
    bool bTEnvMax;//环境温度上限是否为null
    int iRelay;//继电器关联警告
};

//告警存储 数据结构
struct T_AlarmCache {
    int iSensorIndex;
    float fAlarmValue;
    int iAlarmTime;//告警发生时间
    int iRestoreTime;//告警恢复时间 0-告警 >0 恢复
};
struct T_AlarmHistory {
    int iGroupIndex;
    int iPortIndex;
    int iSensorType;
    int iSensorIndex;
    int iAlarmType;
    float fAlarmValue;
    int iAlarmTime;//告警发生时间
    int iRestoreTime;//告警恢复时间
};

//内阻模块 信息和状态
struct T_RInfo {
    int iPortIndex;
    int iRIndex;
    int iGroupIndex;
    bool bOccupied;
    bool bWorking; //true: normal, false-abnormal
};

struct T_RStatus {
    int iIndex;//地址
    bool bWorking;//是否正常工作
    int alarmStatus;//告警状态 -1:未检测， 0：无告警， 1：告警
    int ligthStatus;//告警灯状态 -1:未检测， 0：灭， 1：亮

    float fV;//电压值
    float fT;//温度值
    float fR;//电阻值
    float fVEquilibrium;//电压均衡度
    float fREquilibrium;//内阻均衡度
    float fRChangeRate;//内阻变化率
    int iUpdatedTime; //刷新时间.
    int iRLatestTime;//内阻上次测试的时间
    float fAllVolume;//总放电容量
    int iRemainVolume;//剩余容量%
    int iAllDischargeTime;//总放电时间
    int iRemainDischargeTime;//剩余放电时间
    int iSOH;//蓄电池健康状态指标%
};

//电流模块 信息和状态
struct T_IInfo {
    int iPortIndex;
    int iIIndex;
    int iGroupIndex;
    int bOccupied;
};

struct T_IStatus {
    int iIndex;  //地址
    bool bWorking;//是否正常工作
    float fI;  //电流值
};

//端口的基本信息
struct T_PortInfo {
    int iPortIndex;//端口号
    int iRCnt;//内阻模块数
    int iICnt;//电流模块数
};

//xbus端口下模块信息

struct T_PortR {
    int iRStart;
    int iRCount;
    std::vector<T_RInfo> vctRInfo;
    std::vector<T_RStatus> vctRStatus;
};

//组信息存储数据结构
struct T_GroupInfo {
    int iGroupIndex;
    int iCombineType;
    string sBrand; //电池品牌
    string sModel; //型号 NP-12-100
    float fVStd;//标称电压
    float fIStd;//预估负载电流
    float fVStdFc;//浮充电压
    float fVolStd;//标称容量
    float fIRange;//电流量程
    float fRBaseValue;//内阻基准
    int iIPortIndex;//电流模块使用的端口号
    int iI_Index;//电流模块使用的地址
    int iVPortIndex;//电压模块使用的端口号
    int iV_Index;//电压模块使用的地址
    int iRCnt; //内阻模块个数，即电池节数
    int iICnt; //电流模块个数
    float fVRange;//电压量程
};

//组采集参数 数据结构
struct T_GroupParam {
    int iGroupIndex;
    int iRMeasurePeriod;//内阻采集周期，天
    int iRMeasureDayTime;//内阻采集当天时刻（23:00:00）
    int iRMeasurNextDay; //内阻下次采集的时间（2020-01-01 23:00:00）
    int iRMeasurPreDay;// 内阻上次采集的时间（2020-01-01 23:00:00）

    float fIChargeCondition;//充、放电判断条件
    int iPeriodOnCharge;//充电下采集周期
    //int iPeriodOnDischarge;//放电下采集周期
    int iRetryCollectCnt;//采集重试次数
};

//电池组 状态
struct T_GroupStatus {
    int iGroupIndex;
    float fV; //组电压
    float fI; //组电流
    bool bIWorking;//标记电流模块的工作状态，是否出现通信异常
    bool bWorking;//组的工作状态，是否出现通信异常
    bool batGroupChargeCurrentH;//充电电流过高 	正常=0，告警=1
    bool batGroupDischargeCurrentH;//放电电流过高	正常=0，告警=1
    bool batGroupVoltUneven;//电压不均 	正常=0，告警=1
    bool batGroupResistanceUneven;//内阻不均 	正常=0，告警=1
    float fRAverage;//整组电池的内阻平均值
    float fVAverage;//整组电池的电压平均值
    E_CHARGE_STATUS eChargeStatus; //充放电状态
    int iRemainVolume;//剩余容量，单位 安时
    int iDischargeVolume;//已放电容量 安秒
    int iRemainTime;//放电剩余时间, 单位: min
    int iDischargeTime;//已放电时间, 单位: s
};

//电池组 信息和状态
struct T_Group {
    int iGroupIndex;  //组号
    T_GroupInfo tGroupInfo;  //组信息单元
    T_GroupParam tGroupParam;//采集参数
    T_Threshold tThreshold;  //阈值信息单元

    map<int, T_PortR> mapPortR; //portIndex to PortR
    T_GroupStatus tGroupStatus;  //组基本状态单元
    map<int, std::vector<T_AlarmCache>> mapAlarmList;//int key - FF:Group, F:XBUS, F:Sensor_type, FF:Sensor_index, FF:Alarm_type
};

/*-----------------------------------------北向模块数据结构 BEGIN-----------------------------------------------------*/
//北向SNMP
struct T_Snmp {
    int iPort;  //snmp server端口
    E_SNMP_VER iVersion;//SNMP通讯协议版本
    string sCommunityRead;//团体名(Read)(当通讯协议为SNMP 时)
    string sCommunityWrite;//团体名(Write)(当通讯协议为SNMP 时)
};

//北向ModbusRTU
struct T_ModbusRtu {
    int iSlaveAddr;  //从机地址(当通讯协议为Modbus-RTU 时)
    int iBaudRate;  //波特率(当通讯协议为Modbus-RTU 时)
    int iDataBit;//数据位(当通讯协议为Modbus-RTU 时)
    int iStopBit;//停止位(当通讯协议为Modbus-RTU 时)
    int iCheck;//校验位(当通讯协议为Modbus-RTU 时)
};

//北向Modbus-TCP
struct T_ModbusTcp {
    int iPort;  //端口(当通讯方式为TCP 时)
};

//北向协议类型
struct T_NorthInterface {
    E_NORTH_COMMUNICATE iCommunicateType;  //通讯方式0-以太网， 1-RS485
    E_NORTH_PROTOCOL iProtocol;//协议类型
};
/*------------------------------------------北向模块数据结构 END------------------------------------------------------*/


//南向端口信息
struct T_XbusInfo {
    std::string model;//0:V2.0, 1:V2.1, 2:V2.2, 3:V3.0
    int xbusBaudrate[XBUS_MAX_COM_NUM];
};

//白名单
struct T_WhiteList {
    std::string start_ip;
    std::string end_ip;
    std::string old_start_ip;
    std::string old_end_ip;
};

struct T_EnvStatus {
    float fT1;
    float fT2;
};

struct T_HistoryData {
    float value;
    unsigned int time;
};

struct T_BatHistoryData {
    unsigned short group;
    unsigned short batIndex;
    float value;
};

struct T_GroupHistoryData {
    unsigned short group;
    float value;
};

typedef struct Page {
    unsigned int number;//页码
    unsigned int size; //单页大小
    unsigned int total;
} S_Page;
#endif
