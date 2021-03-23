#ifndef XBUS_DEFINE_H
#define XBUS_DEFINE_H

#include "../xbat_define.h"
#include "../db/db.h"
#include "../common/error_util.h"
#define RESP_LEN_12B 12
#define RESP_LEN_10B 10
#define RESP_LEN_8B 8
#define RESP_LEN_7B 7
#define RESP_LEN_6B 6

enum E_BAT_STATUS {
    BAT_IDLE = 0,
    BAT_AUTO_ADDRESS,
    BAT_R_TEST,
    BAT_BAUDRATE_SET,
};

enum E_R_TEST_STATUS {
    R_TEST_IDLE = 0,
    R_COL_TEST,
    R_AUTO_TEST,
};


enum E_ADDRESS{
    ADDREST_ZERO = 0x0000,
    ADDREST_R_MIN = 0x0001,
    ADDREST_R_MAX = 0x0200,
    ADDREST_I_MIN = 0x8001,
    ADDREST_I_MAX = 0x8010,
    ADDREST_V_MIN = 0x9001,
    ADDREST_V_MAX = 0x9010
};

enum E_XBUSPROTOCOL {
    //Measuring and acquiring
    XBUS_MeasureV = 0x10,
    XBUS_MeasureR = 0x11,
    XBUS_MeasureT = 0x12,
    XBUS_MeasureI = 0x13,
    XBUS_MeasureRCal = 0x14,
    XBUS_MeasureVandT = 0x15,
    XBUS_MeasureGV = 0x16,
    //Calibration
    XBUS_CalV = 0x20,
    XBUS_CalR = 0x21,
    XBUS_CalT = 0x22,
    XBUS_CalI1 = 0x23,
    XBUS_CalI2 = 0x24,
    XBUS_CalV1 = 0x25,
    XBUS_CalV2 = 0x26,
    //Address Auto-Setting
    XBUS_AddrAutoSetting = 0x30,
    //Address Manual-Setting
    XBUS_AddrManualSetting = 0x35,
    XBUS_AddrManualReading = 0x36,
    //I-Sensor Range Setting
    XBUS_SettingISensorRange = 0x40,
    XBUS_SettingVSensorRange = 0x44,
    //Balance Discharge Setting
    XBUS_BalanceDischargeSettingStart = 0x50,
    XBUS_BalanceDischargeSettingStop = 0x51,
    //Alarm Setting
    XBUS_AlarmVHigh = 0xA1,
    XBUS_AlarmVLow = 0xA2,
    XBUS_AlarmRPreSettingLevel = 0xA3,
    XBUS_AlarmTHighLevel = 0xA4,
    XBUS_AlarmTLowLevel = 0xA5,
    XBUS_AlarmIHighLevel = 0xA6,
    //Address Manual Setting
    XBUS_AlarmClear = 0xB0,
    //Baudrate Setting
    XBUS_SettingBaudrate = 0xC3,
	
 	XBUS_GetVersion = 0xD1,
 	XBUS_UpgradeMode = 0x41,
    //local define
    XBUS_AddrSeting = 0x99

};

enum E_GPIO_STATUS {
    GPIO_LOW = 0,
    GPIO_HIGH,
};



/*-----------------------------电池组及相关组件 数据结构-----------------------------*/






#endif //XBUS_DEFINE_H