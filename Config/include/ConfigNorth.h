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

    tuple<string, string, string, string> GetMqttInfo(int index = 0);

    int SetMqttInfo(string, string, string, string);

    int GetModbusTcpInfo();

    int SetModbusTcpInfo(int port);

    tuple<int, int> GetModbusRtuInfo();

    int SetModbusRtuInfo(int addr, int baudrate);

    tuple<int, string, string, string> GetSnmpInfo();

    int SetSnmpInfo(int port, string snmp_write, string snmp_read);

private:
    ConfigNorth();

    ~ConfigNorth();

    ConfigNorth(const ConfigNorth &) = delete;

    ConfigNorth &operator=(const ConfigNorth &) = delete;
};
}
}
