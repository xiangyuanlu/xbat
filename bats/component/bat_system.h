//
// Created by wuzhixi on 2019/10/23.
//

#ifndef XBAT_BAT_SYSTEM_H
#define XBAT_BAT_SYSTEM_H
#include "../common/typedef.h"
#include "../common/crc.h"
#include "xbus/ttys.h"
#include "../db/db.h"
#include "../bat_define.h"


/*-----------------------------系统及接口信息管理---------------------------------*/
class XBatSystem {
public:
    XBatSystem();
    ~XBatSystem();

public:
    bool GetWhiteList(std::vector<T_WhiteList> &vctWhiteList);
    bool GetWhiteList(std::vector<T_WhiteList> &vctWhiteList, int pageStart, int pageSize, int& iTotal);
    bool SetWhiteList(T_WhiteList tWhiteList);
    bool DelWhiteList(T_WhiteList tWhiteList);
    bool DelAllWhiteList();

    bool GetXbusInfo(T_XbusInfo &tXbusInfo);
    bool SetXbusInfo(T_XbusInfo tXbusInfo);

    void AutoMeasure();

private:
    void init();

private:
    T_XbusInfo m_tXbusInfo;
    XBatDb *m_db;
    TableWhiteList *m_pTableWhiteList;
    TableXbusInfo *m_pTableXbusInfo;
};

class XBatNorth {
public:
    XBatNorth();
    ~XBatNorth();

public:
    bool GetNorthInterface(T_NorthInterface &tNorthInterface);
    bool SetNorthInterface(T_NorthInterface tNorthInterface);

    bool GetSnmpConfig(T_Snmp &tSnmp);
    bool SetSnmpConfig(const T_Snmp &tSnmp);

    bool GetModbusTcpConfig(T_ModbusTcp &tModbusTcp);
    bool SetModbusTcpConfig(const T_ModbusTcp &tModbusTcp);

    bool GetModbusRtuConfig(T_ModbusRtu &tModbusRtu);
    bool SetModbusRtuConfig(const T_ModbusRtu &tModbusRtu);

private:
    void init();

private:
    XBatDb *m_db;

    TableNorthInterface *m_pTableNorthInterface;
    TableSnmp *m_pTableSnmp;
    TableModbusTcp *m_pTableModbusTcp;
    TableModbusRtu *m_pTableModbusRtu;
};
#endif //XBAT_BAT_SYSTEM_H
