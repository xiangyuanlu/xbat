#ifndef XBUS_PACK_H
#define XBUS_PACK_H

#include "../common/typedef.h"
#include "../common/crc.h"
#include "ttys.h"
#include "../bat_define.h"

class XBusPack {
public:
    //各协议组包，要求不一样，因此设计成单独的接口
    string PackMeasure(int addr, E_XBUSPROTOCOL cmd);
    //caliPoint: 要校验的目标值， factor：需要先测出当前的值，并计算出目标值和当前值得比例，作为factor
    string PackCalibration(int addr, E_XBUSPROTOCOL cmd, int caliPoint, float factor, bool isRestore = false);
    string PackAutoAddress(int RAddr, int IAddr);//0x30
    string PackManualAddress(E_XBUSPROTOCOL cmd, int RAddr, int IAddr);
    string PackISensorRange(int addr, int data);//0x40
    string PackVSensorRange(int addr, int data);//0x40
    string PackAlarmSet(int addr, E_XBUSPROTOCOL cmd);
    string PackAlarmClear(int addr);//0xB0
    string PackBalanceDischargeSet(int addr, E_XBUSPROTOCOL cmd);
    string PackSettingBaudrate(int addr, int iBaud);
    string PackSettingModIndex(int addr, int type);
private:
    //组包功能为公共接口
    bool pack(string &content);
    string formatAddr(int addr);
};

class XBusUnpack {
    //解包，获取地址、命令
    bool UnpackGetAddrCmd(const string &respStr, string &addr, string &cmd);
    //提取数据采用offset、length进行提取，设计成公共接口，应对各种类型数据要求
    bool UnpackGetData(const string &respStr, int dataOffset, int dataLen, string &data);
};


#endif //XBUS_PACK_H