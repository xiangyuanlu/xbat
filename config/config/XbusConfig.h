//
// Created by wuzhixi on 2021/4/29.
//

#ifndef XBAT_X86_XBUS_H
#define XBAT_X86_XBUS_H

#include <string>
#include "../../xbat_define.h"

using namespace std;

class XbusInfo {
public:
    int type = -1;
    int addr = -1;
    int version = 2;
    string name = "";
    string device = "";
    int baudrate = 1200;
    string ip = "";
    int port = -1;
};

class XbusConfig {
public:
    static XbusConfig *Inst() {
        if (m_xbus != nullptr) {
            return m_xbus;
        }

        m_xbus = new XbusConfig();
        return m_xbus;
    }

    XbusConfig();
    ~XbusConfig();

    int GetType(unsigned int id);
    int GetAddr(unsigned int id);
    int GetVersion(unsigned int id);
    string GetName(unsigned int id);
    string GetDevice(unsigned int id);
    int GetBaudrate(unsigned int id);
    string GetIp(unsigned int id);
    int GetPort(unsigned int id);

    bool SetType(unsigned int id, int type);
    bool SetAddr(unsigned int id, int addr);
    bool SetVersion(unsigned int id, int version);
    bool SetName(unsigned int id, string name);
    bool SetDevice(unsigned int id, string device);
    bool SetBaudrate(unsigned int id, int baudrate);
    bool SetIp(unsigned int id, string ip);
    bool SetPort(unsigned int id, int port);

    void SaveFile();
private:

private:
    static XbusConfig *m_xbus;
    XbusInfo xbusInfo[XBUS_MAX_COM_NUM];
    int xbusNum = 0;
};


#endif //XBAT_X86_XBUS_H
