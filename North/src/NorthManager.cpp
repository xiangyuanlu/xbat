#include <NorthManager.h>
#include <iostream>
#include <spdlog/spdlog.h>
#include <thread>
#include <ConfigNorth.h>
#include <modbus/modbus_service.h>
#include <snmp/snmp_service.h>
#include <mqtt/mqttClient.h>
#include <GroupManager.h>
#include <HwAgent.h>

using namespace Xbat;
using namespace Xbat::Config;
namespace Xbat {
namespace XNorth {

NorthManager::NorthManager() {
    auto &nConfig = ConfigNorth::GetInstance();
    allProtocolEnable_ = nConfig.GetAllProtocolEnable();
    if (!allProtocolEnable_) {//只启用一种协议
        string protocol = nConfig.GetCurProtocol();
        StartNorth(protocol);
    } else {//多种北向协议同时启用
        StartNorth(N_MQTT);
        StartNorth(N_Modbus_TCP);
        StartNorth(N_Modbus_RTU);
        StartNorth(N_SNMP);
    }

    lastSetSleepTime_ = 0;
    sleepConfig_ = 0;
    checkIntervalTime_ = 0;
    auto sleepConfig = nConfig.GetSleepConfig();
    sleepConfig_ = std::get<0>(sleepConfig);
    checkIntervalTime_ = std::get<1>(sleepConfig);

    sleepStatus_ = nConfig.GetSleepStatus();
    //启动线程检查北向，确定是否需要休眠
    thread tm(&NorthManager::CheckNorthSleep, this);
    tm.detach();
}

NorthManager::~NorthManager() {}

NorthManager &NorthManager::GetInstance() {
    static NorthManager mng;
    return mng;
}

int NorthManager::SetSleepConfig(int status, int time) {
    checkIntervalTime_ = time;
    sleepConfig_ = status;
    lastSetSleepTime_ = 0;
    return 0;
}

int NorthManager::GetSleepStatus() {
    return sleepStatus_;
}

//int NorthManager::SetSleepStatus(int status) {
//    std::unique_lock<mutex> lk(mtxConfig_);
//    lastSetSleepTime_ = std::time(nullptr);
//    sleepStatus_ = status;
//    ConfigNorth::GetInstance().SetSleepStatus(sleepStatus_);
//    return 0;
//}

int NorthManager::StartNorth(string name) {
    StopNorth(name);
    std::this_thread::sleep_for(200ms);

    auto &nConfig = ConfigNorth::GetInstance();
    if (name == N_MQTT) {
        auto[ip, port, name] = nConfig.GetMqttInfo();
        //获取sn
        string sn = "";
        auto& hw = Util::HwAgent::GetInstance();
        int err = hw.GetSN(sn);
        if (sn == "") {
            SPDLOG_ERROR("Get sn error, code:{0}", err);
            sn = "888888";
        }
        auto north = make_shared<MqttClient>(sn, ip, port, name);
        north->Start();
        std::unique_lock<mutex> lk(mtxNorth_);
        mpNorth_[N_MQTT] = north;
    } else if (name == N_Modbus_TCP) {
        auto[port, byteModel] = nConfig.GetModbusTcpInfo();
        auto north = make_shared<ModbusService>(port, byteModel);
        north->Start();
        std::unique_lock<mutex> lk(mtxNorth_);
        mpNorth_[N_Modbus_TCP] = north;
    } else if (name == N_Modbus_RTU) {
        auto[slave_addr, baudrate, data_format, com, byteModel] = nConfig.GetModbusRtuInfo();
        auto north = make_shared<ModbusService>(slave_addr, com, baudrate, data_format, byteModel);
        north->Start();
        std::unique_lock<mutex> lk(mtxNorth_);
        mpNorth_[N_Modbus_RTU] = north;
    } else if (name == N_SNMP) {
        auto[port, snmp_version, snmp_write, snmp_read] = nConfig.GetSnmpInfo();
        auto north = make_shared<SnmpService>(port, snmp_version, snmp_write, snmp_read);
        north->Start();
        std::unique_lock<mutex> lk(mtxNorth_);
        mpNorth_[N_SNMP] = north;
    } else {
        SPDLOG_ERROR("Can not start north {0}", name.c_str());
        return -1;
    }
    SPDLOG_ERROR("Start north {0}", name.c_str());
    return 0;
}


int NorthManager::StopNorth(string name) {
    std::unique_lock<mutex> lk(mtxNorth_);
    if (allProtocolEnable_) {
        if (mpNorth_.find(name) != mpNorth_.end()) {
            if (mpNorth_[name] != nullptr) {
                mpNorth_[name]->Stop();
                mpNorth_.erase(name);
            }
        }
    } else {
        for (auto north : mpNorth_) {
            if (north.second != nullptr) {
                north.second->Stop();
            }
        }
        mpNorth_.clear();
    }
    return 0;
}

void NorthManager::CheckNorthSleep() {
    GroupManager& groupMgr = GroupManager::GetInstance();
    auto &nConfig = ConfigNorth::GetInstance();
    while (true) {
        this_thread::sleep_for(100ms);

        if (sleepConfig_ == 0) {//关闭休眠功能
            if (sleepStatus_ == 1) {//当前属于休眠状态，执行唤醒
                int curTime = std::time(nullptr);
                if ( curTime - lastSetSleepTime_ < checkIntervalTime_*60) {
                    continue;
                }
                SPDLOG_INFO("Set Xbus Awaken.");
                //当处于休眠状态，且收到采集。执行唤醒
                int rc = groupMgr.SetSleepStatus(0, true);
                if (rc != 0) {
                    lastSetSleepTime_ = std::time(nullptr);
                    groupMgr.SetSleepStatus(1, false);
                } else {
                    lastSetSleepTime_ = 0;
                    sleepStatus_ = 0;
                    nConfig.SetSleepStatus(sleepStatus_);
                    nConfig.FileChange();
                    nConfig.Save();
                }
            }

            continue;
        }

        {
            std::unique_lock<mutex> lk(mtxNorth_);
            for (auto north : mpNorth_) {
                if (north.second != nullptr) {
                    int t = north.second->GetLastNorthTime();
                    lastNorthTime_ = lastNorthTime_ > t ? lastNorthTime_ : t;
                }
            }
        }


        int curTime = std::time(nullptr);
        if (lastNorthTime_ == 0 && sleepStatus_ == 0) lastNorthTime_ = curTime;
        lastNorthTime_ = lastNorthTime_ > curTime ? curTime : lastNorthTime_;//当系统时间被修改时重置

        if (sleepStatus_ == 0 && curTime - lastNorthTime_ > checkIntervalTime_*60 &&
        curTime - lastSetSleepTime_ > checkIntervalTime_*60) {//当前状态为唤醒状态，且长时间没采集数据，设置全部模块休眠
            SPDLOG_ERROR("Set Xbus Sleep.");
            //当前状态处于唤醒状态，执行休眠
            int rc = groupMgr.SetSleepStatus(1, true);
            if (rc != 0) {//执行失败，将全部模块唤醒
                lastSetSleepTime_ = std::time(nullptr);
                groupMgr.SetSleepStatus(0, false);
                SPDLOG_ERROR("Set Xbus Sleep Failed.");
            } else {
                lastSetSleepTime_ = 0;
                sleepStatus_ = 1;
                nConfig.SetSleepStatus(sleepStatus_);
                nConfig.FileChange();
                nConfig.Save();
                SPDLOG_ERROR("Set Xbus Sleep Success.");
            }
        }

        //当前状态为休眠状态，收到北向采集数据，设置全部模块唤醒
        if (sleepStatus_ == 1 && curTime - lastNorthTime_ < checkIntervalTime_*60 &&
                curTime - lastSetSleepTime_ > checkIntervalTime_*60) {

            SPDLOG_ERROR("Set Xbus Awaken.");
            //当处于休眠状态，且收到采集。执行唤醒
            int rc = groupMgr.SetSleepStatus(0, true);
            if (rc != 0) {
                lastSetSleepTime_ = std::time(nullptr);
                groupMgr.SetSleepStatus(1, false);
                SPDLOG_ERROR("Set Xbus Awaken Failed.");
            } else {
                lastSetSleepTime_ = 0;
                sleepStatus_ = 0;
                nConfig.SetSleepStatus(sleepStatus_);
                nConfig.FileChange();
                nConfig.Save();
                SPDLOG_ERROR("Set Xbus Awaken Success.");
            }
        }

    }
}

void NorthManager::CheckIPWhiteList() {
    std::unique_lock<mutex> lk(mtxNorth_);
    for (auto north : mpNorth_) {
        if (north.second != nullptr) {
            north.second->CheckIPWhiteList();
        }
    }
}

void NorthManager::SetLastNorthTime() {
    lastSetSleepTime_ = 0;
    lastNorthTime_ = std::time(nullptr);
}
}
}

