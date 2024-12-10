#include <ConfigNorth.h>
#include "../../Bat/include/XbatDefine.h"
#include <UtilFile.h>
#include <unistd.h>

namespace Xbat {
namespace Config {

ConfigNorth::ConfigNorth() {
    if(0 == access("/proc/net/can",F_OK)){
        PeelFile("north_v3.toml");
        fullPath_ = CurrentDir() + "/Config/north_v3.toml";
    }else{
        PeelFile("north.toml");
        fullPath_ = CurrentDir() + "/Config/north.toml";
    }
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

int ConfigNorth::SetCurProtocol(string protocol) {
    std::unique_lock<mutex> lk(mtxFile_);
    tableToml_.insert_or_assign("CurProtocol", protocol);
    return 0;
}

tuple<string, int, string> ConfigNorth::GetMqttInfo(int index) {
    string ip = tableToml_[N_MQTT][index]["ip"].value_or("");
    int port = tableToml_[N_MQTT][index]["port"].value_or(0);
    string name = tableToml_[N_MQTT][index]["name"].value_or("");
    return {ip, port, name};
}

int ConfigNorth::SetMqttInfo(string ip, int port, string name, int index) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_[N_MQTT][index].as_table();
    if (info) {
        info->insert_or_assign("ip", ip);
        info->insert_or_assign("port", port);
        info->insert_or_assign("name", name);
    }
    return 0;
}

tuple<int, int> ConfigNorth::GetModbusTcpInfo() {
    int port = tableToml_[N_Modbus_TCP]["port"].value_or(502);
    int byteModel = tableToml_[N_Modbus_TCP]["byteModel"].value_or(1);
    return {port, byteModel};
}

int ConfigNorth::SetModbusTcpInfo(int port) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_[N_Modbus_TCP].as_table();
    if (info) {
        info->insert_or_assign("port", port);

    } else {
        toml::table tb;
        tb.insert_or_assign("port", port);
        tableToml_.insert_or_assign(N_Modbus_TCP, tb);
    }
    return 0;
}

tuple<int, int, string, string, int> ConfigNorth::GetModbusRtuInfo() {
    int slave_addr = tableToml_[N_Modbus_RTU]["slave_addr"].value_or(1);
    int baudrate = tableToml_[N_Modbus_RTU]["baudrate"].value_or(9600);
    string data_format = tableToml_[N_Modbus_RTU]["data_format"].value_or("8、N、1");
    string com = tableToml_[N_Modbus_RTU]["com"].value_or("/dev/ttyS2");
    int byteModel = tableToml_[N_Modbus_RTU]["byteModel"].value_or(1);
    return {slave_addr, baudrate, data_format, com, byteModel};
}

int ConfigNorth::SetModbusRtuInfo(int addr, int baudrate) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_[N_Modbus_RTU].as_table();
    if (info) {
        info->insert_or_assign("slave_addr", addr);
        info->insert_or_assign("baudrate", baudrate);
    } else {
        toml::table tb;
        tb.insert_or_assign("slave_addr", addr);
        tb.insert_or_assign("baudrate", baudrate);
        tableToml_.insert_or_assign(N_Modbus_RTU, tb);
    }
    return 0;
}

tuple<int, int, string, string, int> ConfigNorth::GetModbusRtuSInfo() {
    int slave_addr = tableToml_[N_Modbus_RTU_S]["slave_addr"].value_or(1);
    int baudrate = tableToml_[N_Modbus_RTU_S]["baudrate"].value_or(9600);
    string data_format = tableToml_[N_Modbus_RTU_S]["data_format"].value_or("8、N、1");
    string com = tableToml_[N_Modbus_RTU_S]["com"].value_or("/dev/ttyS2");
    int byteModel = tableToml_[N_Modbus_RTU_S]["byteModel"].value_or(1);
    return {slave_addr, baudrate, data_format, com, byteModel};
}

int ConfigNorth::SetModbusRtuSInfo(int addr, int baudrate) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_[N_Modbus_RTU_S].as_table();
    if (info) {
        info->insert_or_assign("slave_addr", addr);
        info->insert_or_assign("baudrate", baudrate);
    } else {
        toml::table tb;
        tb.insert_or_assign("slave_addr", addr);
        tb.insert_or_assign("baudrate", baudrate);
        tableToml_.insert_or_assign(N_Modbus_RTU_S, tb);
    }
    return 0;
}

tuple<int, string, string, string> ConfigNorth::GetSnmpInfo() {
    int port = tableToml_[N_SNMP]["port"].value_or(161);
    string snmp_version = tableToml_[N_SNMP]["snmp_version"].value_or("SNMPv2c");
    string snmp_write = tableToml_[N_SNMP]["snmp_write"].value_or("private");
    string snmp_read = tableToml_[N_SNMP]["snmp_read"].value_or("public");
    string snmp_file = tableToml_[N_SNMP]["snmp_file"].value_or("");
    return {port, snmp_version, snmp_write, snmp_read};
}

int ConfigNorth::SetSnmpInfo(int port, string snmp_write, string snmp_read) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_[N_SNMP].as_table();
    if (info) {
        info->insert_or_assign("port", port);
        info->insert_or_assign("snmp_write", snmp_write);
        info->insert_or_assign("snmp_read", snmp_read);
    } else {
        toml::table tb;
        tb.insert_or_assign("port", port);
        tb.insert_or_assign("snmp_write", snmp_write);
        tb.insert_or_assign("snmp_read", snmp_read);
        tableToml_.insert_or_assign(N_SNMP, tb);
    }
    return 0;
}

tuple<int, int> ConfigNorth::GetSleepConfig() {
    int status = tableToml_["Sleep"]["configStatus"].value_or(0);
    int time = tableToml_["Sleep"]["time"].value_or(30);
    return {status, time};
}

int ConfigNorth::SetSleepConfig(int status, int time) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_["Sleep"].as_table();
    if (info) {
        info->insert_or_assign("configStatus", status);
        if (status) {
            info->insert_or_assign("time", time);
        }
    } else {
        toml::table tb;
        tb.insert_or_assign("configStatus", status);
        if (status) {
            tb.insert_or_assign("time", time);
        }
        tableToml_.insert_or_assign("Sleep", tb);
    }
    return 0;

}

int ConfigNorth::GetSleepStatus() {
    int status = 0;
    string path = CurrentDir() + "/Data/NorthStatus";
    Util::OSFile file;
    file.OpenNormal(path.c_str(), false);
    if (file.IsOpen() && file.FileSize() > 0) {
        char buf[2] = {0};
        file.Read(buf, 1);
        status = atoi(buf);
    } else {
        status = tableToml_["Sleep"]["sleepStatus"].value_or(0);
    }
    file.Close();
    return status;
}

int ConfigNorth::SetSleepStatus(int status) {
    string path = CurrentDir() + "/Data/NorthStatus";
    string temp = to_string(status);
    if (!Util::FileTool::PathExists(path.c_str())) {
        Util::FileTool::MakeParentPath(path.c_str());
    }
    fstream out(path, ios::out | ios::binary);
    if (out.is_open()) {
        out.write(temp.c_str(), 1);
        out.close();
    }
    return 0;
}

bool ConfigNorth::GetCapCheckSwitch() {
    return tableToml_["CapCheckSwitch"].value_or(false);
}

}
}