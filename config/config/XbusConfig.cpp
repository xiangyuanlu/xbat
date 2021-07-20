//
// Created by wuzhixi on 2021/4/29.
//

#include "XbusConfig.h"
#include "../../common/json/CJsonObject.h"

XbusConfig *XbusConfig::m_xbus = nullptr;

XbusConfig::XbusConfig() {
    CJsonObject obj;
    CJsonObject xbus;
    string configFile = CurrentDir() + "/config/global/XbusConfig.json";
    if (obj.BindFile(configFile) && obj.Get("XBUS", xbus)) {
        if (xbus.IsArray()) {
            xbusNum = xbus.GetArraySize();
            for (int i = 0; i < xbusNum; i++) {
                xbus[i].Get("name", xbusInfo[i].name);
                xbus[i].Get("type", xbusInfo[i].type);
                xbus[i].Get("addr", xbusInfo[i].addr);
                xbus[i].Get("version", xbusInfo[i].version);
                if (xbusInfo[i].type == 0) {
                    xbus[i].Get("device", xbusInfo[i].device);
                    xbus[i].Get("baudrate", xbusInfo[i].baudrate);
                } else {
                    xbus[i].Get("ip", xbusInfo[i].ip);
                    xbus[i].Get("port", xbusInfo[i].port);
                }
                if (i >= XBUS_MAX_COM_NUM) break;
            }
        }
    }
}

XbusConfig::~XbusConfig() {
}

int XbusConfig::GetType(unsigned int id) {
    if (id > xbusNum) return -1;
    return xbusInfo[id].type;
}

int XbusConfig::GetAddr(unsigned int id) {
    if (id > xbusNum) return -1;
    return xbusInfo[id].addr;
}

int XbusConfig::GetVersion(unsigned int id) {
    if (id > xbusNum) return -1;
    return xbusInfo[id].version;
}

string XbusConfig::GetName(unsigned int id) {
    if (id > xbusNum) return "";
    return xbusInfo[id].name;
}

string XbusConfig::GetDevice(unsigned int id) {
    if (id > xbusNum) return "";
    return xbusInfo[id].device;
}

int XbusConfig::GetBaudrate(unsigned int id) {
    if (id > xbusNum) return -1;
    return xbusInfo[id].baudrate;
}

string XbusConfig::GetIp(unsigned int id) {
    if (id > xbusNum) return "";
    return xbusInfo[id].ip;
}

int XbusConfig::GetPort(unsigned int id) {
    if (id > xbusNum) return -1;
    return xbusInfo[id].port;
}

bool XbusConfig::SetType(unsigned int id, int type) {
    if (id > xbusNum) return false;
    xbusInfo[id].type = type;
    return true;
}
bool XbusConfig::SetAddr(unsigned int id, int addr) {
    if (id > xbusNum) return false;
    xbusInfo[id].addr = addr;
    return true;
}

bool XbusConfig::SetVersion(unsigned int id, int version) {
    if (id > xbusNum) return false;
    xbusInfo[id].version = version;
    return true;
}

bool XbusConfig::SetName(unsigned int id, string name) {
    if (id > xbusNum) return false;
    xbusInfo[id].name = name;
    return true;
}

bool XbusConfig::SetDevice(unsigned int id, string device) {
    if (id > xbusNum) return false;
    xbusInfo[id].device = device;
    return true;
}

bool XbusConfig::SetBaudrate(unsigned int id, int baudrate) {
    if (id > xbusNum) return false;
    xbusInfo[id].baudrate = baudrate;
    return true;
}

bool XbusConfig::SetIp(unsigned int id, string ip) {
    if (id > xbusNum) return false;
    xbusInfo[id].ip = ip;
    return true;
}

bool XbusConfig::SetPort(unsigned int id, int port) {
    if (id > xbusNum) return false;
    xbusInfo[id].port = port;
    return true;
}

void XbusConfig::SaveFile() {
    CJsonObject rootObj;
    rootObj.AddEmptySubArray("XBUS");
    for (int i=0; i<xbusNum; i++) {
        CJsonObject obj;
        obj.Set("id", i);
        obj.Set("type", xbusInfo[i].type);
        obj.Set("addr", xbusInfo[i].addr);
        obj.Set("version", xbusInfo[i].version);
        obj.Set("name", xbusInfo[i].name);
        if (xbusInfo[i].type == 0) {
            obj.Set("device", xbusInfo[i].device);
            obj.Set("baudrate", xbusInfo[i].baudrate);
        } else {
            obj.Set("ip", xbusInfo[i].ip);
            obj.Set("port", xbusInfo[i].port);
        }
        rootObj["XBUS"].Add(obj);
    }
    string configFile = CurrentDir() + "/config/global/XbusConfig.json";
    rootObj.SaveFile(configFile);

}