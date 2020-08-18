//
// Created by wuzhixi on 2019/12/11.
//

#ifndef XBAT_NORTH_SERVER_H
#define XBAT_NORTH_SERVER_H

#include "modbus/modbus_service.h"
#include "north_define.h"
#include "snmp/snmp_service.h"

class NorthService {
public:
    static NorthService *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new NorthService();
        return m_pInst;
    }
    void SetNorthTimeout(int northTo);
    bool NorthTimeout();
    void Start();
    void SetSnmpConfigPath(const string &configFile);
    void SetModbusConfigPath(const string &configFile);
    void UpdateValue(const string &resource_id, const string &value);
    void DeleteGroup(int group);
    E_NORTH_PROTOCOL GetNorthProtocol();
private:
    static NorthService *m_pInst;
    int northTimeout;
    NorthService();
    ~NorthService();

    void stop();
    void startSnmpService();

private:
    ModbusService *m_pModbusService;
    SnmpService *m_pSnmpService;

    string m_sSnmpConfigFile;
    string m_sModbusConfigFile;

    T_NorthInterface m_tNorthInterface;
    T_Snmp m_tSnmp;
    mutex m_mutex;
};

#endif //XBAT_NORTH_SERVER_H
