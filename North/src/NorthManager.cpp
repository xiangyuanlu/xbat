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

    if (protocol == "MQTT") {
        js["type"] = 0;
        auto data = nConfig.GetMqttInfo();
        js["ip"] = std::get<0>(data);
        js["port"] = std::get<1>(data);
        js["name"] = std::get<2>(data);
        js["id"] = std::get<3>(data);
    } else if (protocol == "Modbus-TCP") {
        js["type"] = 0;
        auto data = nConfig.GetModbusTcpInfo();
        js["port"] = data;
    } else if (protocol == "Modbus_RTU") {
        js["type"] = 1;
        auto data = nConfig.GetModbusRtuInfo();
        js["slave_addr"] = std::get<0>(data);
        js["baudrate"] = std::get<1>(data);
        js["data_format"] = "8、N、1";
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
    int type = js["type"].get<int>();
    string protocol = js["protocol"].get<string>();
    int relay_alarm = js["relay_alarm"].get<int>();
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

