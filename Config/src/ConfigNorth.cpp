#include <ConfigNorth.h>

namespace Xbat {
namespace Config {

ConfigNorth::ConfigNorth() {
    PeelFile("north.toml");
    fullPath_ = CurrentDir() + "/Config/north.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigNorth::~ConfigNorth() {}

ConfigNorth &ConfigNorth::GetInstance() {
    static ConfigNorth cfg;
    return cfg;
}

bool ConfigNorth::GetAllProtocolEnable() {
    return false;
}

string ConfigNorth::GetCurProtocol() {
    return "Modbus-TCP";
}

tuple<string, string, string, string> ConfigNorth::GetMqttInfo(int index) {
    return {"","","",""};
}

int ConfigNorth::SetMqttInfo(string, string, string, string) {
    return 0;
}

int ConfigNorth::GetModbusTcpInfo() {
    return 0;
}

int ConfigNorth::SetModbusTcpInfo(int port) {
    return 0;

}

tuple<int, int> ConfigNorth::GetModbusRtuInfo() {
    return {0, 0};
}

int ConfigNorth::SetModbusRtuInfo(int addr, int baudrate) {
    return 0;

}

tuple<int, string, string, string> ConfigNorth::GetSnmpInfo() {
    return {0 , "", "", ""};
}

int ConfigNorth::SetSnmpInfo(int port, string snmp_write, string snmp_read) {
    return 0;

}


}
}