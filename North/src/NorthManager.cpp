#include <NorthManager.h>
#include <iostream>
#include <spdlog/spdlog.h>
#include <thread>
#include <ConfigNorth.h>

using namespace Xbat::Config;
namespace Xbat {

NorthManager::NorthManager() {

}

NorthManager::~NorthManager() {}

NorthManager &NorthManager::GetInstance() {
    static NorthManager mng;
    return mng;
}

json NorthManager::GetProtocolInfo() {
    json js;
    auto& nConfig = ConfigNorth::GetInstance();
    string protocol = nConfig.GetCurProtocol();
    js["protocol"] = protocol;

    if (protocol == N_MQTT) {
        js["type"] = 0;
        auto data = nConfig.GetMqttInfo();
        js["ip"] = std::get<0>(data);
        js["port"] = std::get<1>(data);
        js["name"] = std::get<2>(data);
        js["id"] = std::get<3>(data);
    } else if (protocol == N_Modbus_TCP) {
        js["type"] = 0;
        auto data = nConfig.GetModbusTcpInfo();
        js["port"] = std::get<0>(data);
    } else if (protocol == N_Modbus_RTU) {
        js["type"] = 1;
        auto data = nConfig.GetModbusRtuInfo();
        js["slave_addr"] = std::get<0>(data);
        js["baudrate"] = std::get<1>(data);
        js["data_format"] = std::get<2>(data);
    } else {
        js["type"] = 0;
        auto data = nConfig.GetSnmpInfo();
        js["port"] = std::get<0>(data);
        js["snmp_version"] = std::get<1>(data);
        js["snmp_read"] = std::get<2>(data);
        js["snmp_write"] = std::get<3>(data);
    }
    return js;
}

int NorthManager::SetProtocol(const json& js) {
    auto& nConfig = ConfigNorth::GetInstance();
    string protocol = js["protocol"].get<string>();
    nConfig.SetCurProtocol(protocol);
    if (protocol == N_MQTT) {
        string ip = js["ip"].get<string>();
        int32_t port = js["port"].get<int32_t>();
        string name = js["name"].get<string>();
        nConfig.SetMqttInfo(ip, port, name);
    } else if (protocol == N_Modbus_TCP) {
        int32_t port = js["port"].get<int32_t>();
        nConfig.SetModbusTcpInfo(port);
    } else if (protocol == N_Modbus_RTU) {
        int32_t slave_addr = js["slave_addr"].get<int32_t>();
        int32_t baudrate = js["baudrate"].get<int32_t>();
        nConfig.SetModbusRtuInfo(slave_addr, baudrate);
    } else {
        int32_t port = js["port"].get<int32_t>();
        string snmp_read = js["snmp_read"].get<string>();
        string snmp_write = js["snmp_write"].get<string>();
        nConfig.SetSnmpInfo(port, snmp_write, snmp_read);
    }

    return 0;
}

json NorthManager::GetSleepConfig() {
    json js;
    auto& nConfig = ConfigNorth::GetInstance();
    string protocol = nConfig.GetCurProtocol();
    auto data = nConfig.GetSleepConfig();
    js["status"] = std::get<0>(data);
    js["time"] = std::get<1>(data);
    return js;
}

int NorthManager::SetSleepConfig(int stauts, int time) {
    auto& nConfig = ConfigNorth::GetInstance();
    nConfig.SetSleepConfig(stauts, time);
    return 0;
}

int NorthManager::GetSleepStatus() {
    return 0;
}

int NorthManager::SetModbusTcp() {
    return 0;

}

int NorthManager::SetModbusRtu() {
    return 0;

}

int NorthManager::SetMqtt() {
    return 0;

}

int NorthManager::SetSnmp() {
    return 0;

}

}

