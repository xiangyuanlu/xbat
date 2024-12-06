#pragma once

#include <Config.h>

namespace Xbat {
namespace Config {

class ConfigNorth : public Config {
public:
    static ConfigNorth &GetInstance();

public:
    bool GetAllProtocolEnable();

    string GetCurProtocol();

    int SetCurProtocol(string protocol);

    tuple<string, int, string> GetMqttInfo(int index = 0);

    int SetMqttInfo(string ip, int port, string name, int index = 0);

    tuple<int, int> GetModbusTcpInfo();

    int SetModbusTcpInfo(int port);

    tuple<int, int, string, string, int> GetModbusRtuInfo();

    int SetModbusRtuInfo(int addr, int baudrate);

    tuple<int, int, string, string, int> GetModbusRtuSInfo();

    int SetModbusRtuSInfo(int addr, int baudrate);

    tuple<int, string, string, string> GetSnmpInfo();

    int SetSnmpInfo(int port, string snmp_write, string snmp_read);

    tuple<int, int> GetSleepConfig();

    int SetSleepConfig(int status, int time);

    int GetSleepStatus();

    int SetSleepStatus(int status);

    bool GetCapCheckSwitch();
private:
    ConfigNorth();

    ~ConfigNorth();

    ConfigNorth(const ConfigNorth &) = delete;

    ConfigNorth &operator=(const ConfigNorth &) = delete;
};
}
}
