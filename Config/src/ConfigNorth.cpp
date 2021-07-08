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
    return tableToml_["AllProtocolEnable"].value_or(false);
}

string ConfigNorth::GetCurProtocol() {
    return tableToml_["CurProtocol"].value_or(N_Modbus_TCP);
}

tuple<string, int, string, string> ConfigNorth::GetMqttInfo(int index) {
    string ip = tableToml_[N_MQTT][index]["ip"].value_or("");
    int port = tableToml_[N_MQTT][index]["port"].value_or(0);
    string name = tableToml_[N_MQTT][index]["name"].value_or("");
    string id = tableToml_[N_MQTT][index]["id"].value_or("");
    return {ip, port, name, id};
}

int ConfigNorth::SetMqttInfo(string ip, int port, string name, int index) {
    tableToml_[N_MQTT][index]["ip"].value<string>() = ip;
    tableToml_[N_MQTT][index]["port"].value<int32_t>() = port;
    tableToml_[N_MQTT][index]["name"].value<string>() = name;
    FileChange();
    Save();
    return 0;
}

tuple<int, string> ConfigNorth::GetModbusTcpInfo() {
    int port = tableToml_[N_Modbus_TCP]["port"].value_or(502);
    string modbus_file = tableToml_[N_Modbus_TCP]["modbus_file"].value_or("");
    return {port, modbus_file};
}

int ConfigNorth::SetModbusTcpInfo(int port) {
    tableToml_[N_Modbus_TCP]["port"].value<int32_t>() = port;
    FileChange();
    Save();
    return 0;
}

tuple<int, int, string, string, string> ConfigNorth::GetModbusRtuInfo() {
    int slave_addr = tableToml_[N_Modbus_TCP]["slave_addr"].value_or(1);
    int baudrate = tableToml_[N_Modbus_TCP]["baudrate"].value_or(9600);
    string data_format = tableToml_[N_Modbus_TCP]["data_format"].value_or("8、N、1");
    string com = tableToml_[N_Modbus_TCP]["com"].value_or("/dev/ttyS2");
    string modbus_file = tableToml_[N_Modbus_TCP]["modbus_file"].value_or("");

    return {slave_addr, baudrate, data_format, com, modbus_file};
}

int ConfigNorth::SetModbusRtuInfo(int addr, int baudrate) {
    tableToml_[N_Modbus_RTU]["slave_addr"].value<int32_t>() = addr;
    tableToml_[N_Modbus_RTU]["baudrate"].value<int32_t>() = baudrate;
    FileChange();
    Save();
    return 0;
}

tuple<int, string, string, string, string> ConfigNorth::GetSnmpInfo() {
    int port = tableToml_[N_SNMP]["port"].value_or(161);
    string snmp_version = tableToml_[N_SNMP]["snmp_version"].value_or("SNMPv2c");
    string snmp_write = tableToml_[N_SNMP]["snmp_write"].value_or("private");
    string snmp_read = tableToml_[N_SNMP]["snmp_read"].value_or("public");
    string snmp_file = tableToml_[N_SNMP]["snmp_file"].value_or("");
    return {port, snmp_version, snmp_write, snmp_read, snmp_file};
}

int ConfigNorth::SetSnmpInfo(int port, string snmp_write, string snmp_read) {
    tableToml_[N_SNMP]["port"].value<int32_t>() = port;
    tableToml_[N_SNMP]["snmp_write"].value<string>() = snmp_write;
    tableToml_[N_SNMP]["snmp_read"].value<string>() = snmp_read;
    FileChange();
    Save();
    return 0;
}


}
}