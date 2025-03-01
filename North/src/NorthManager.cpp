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

    sleepConfig_ = Sleep_Disable;
    checkIntervalTime_ = 0;
    auto sleepConfig = nConfig.GetSleepConfig();
    sleepConfig_ = (NorthSleepConfig)std::get<0>(sleepConfig);
    checkIntervalTime_ = std::get<1>(sleepConfig);
    sleepStatus_ = (NorthSleepStatus)nConfig.GetSleepStatus();

    // TODO 后续修改只有开启休眠时才启动线程
    //启动线程检查北向，确定是否需要休眠或者唤醒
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
    sleepConfig_ = (NorthSleepConfig)status;
 	lastSetSleepTime_ = 0;
    return 0;
}

int NorthManager::GetSleepStatus() {
    return sleepStatus_;
}

int NorthManager::StartNorth(string name) {
    StopNorth(name);
    std::this_thread::sleep_for(500ms); //留下足够时间让北向接口stop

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
    }else if (name == N_Modbus_RTU_S) {
        auto[slave_addr, baudrate, data_format, com, byteModel] = nConfig.GetModbusRtuSInfo();
        auto north = make_shared<ModbusService>(slave_addr, com, baudrate, data_format, byteModel, true);
        north->Start();
        std::unique_lock<mutex> lk(mtxNorth_);
        mpNorth_[N_Modbus_RTU_S] = north;
    }
     else {
        SPDLOG_ERROR("Can not start north {0}", name.c_str());
        return -1;
    }
    SPDLOG_INFO("Start north {0}", name.c_str());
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

bool NorthManager::GetConnectStatus(){
    if(mpNorth_.count(N_MQTT) > 0){
        if(nullptr != mpNorth_[N_MQTT]){
            return mpNorth_[N_MQTT]->GetConnectStatus();
        }
    }
    return true;
}

void NorthManager::CheckNorthSleep() {
    GroupManager& groupMgr = GroupManager::GetInstance();
    auto &nConfig = ConfigNorth::GetInstance();
    while (true) {
        this_thread::sleep_for(500ms);

        if (sleepConfig_ == Sleep_Disable) {//关闭休眠功能
            if (sleepStatus_ == S_Status_Sleep) {//当前属于休眠状态，执行唤醒
                SPDLOG_INFO("Set Xbus Awaken.");
                //当处于休眠状态。执行唤醒
                groupMgr.SetSleepStatus(SensorSleepStatus::SENSOR_AWAKEN, false);
                lastSetSleepTime_ = 0;
                sleepStatus_ = S_Status_Normal;
                nConfig.SetSleepStatus(sleepStatus_);
                lastNorthTime_ = std::time(nullptr);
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
        if (lastNorthTime_ == 0 && sleepStatus_ == S_Status_Normal) lastNorthTime_ = curTime;
        lastNorthTime_ = lastNorthTime_ > curTime ? curTime : lastNorthTime_;//当系统时间被修改时重置

        if (sleepStatus_ == S_Status_Normal && curTime - lastNorthTime_ > checkIntervalTime_*60 &&
        curTime - lastSetSleepTime_ > checkIntervalTime_*60) {//当前状态为唤醒状态，且长时间没采集数据，设置全部模块休眠
            SPDLOG_INFO("Set Xbus Sleep.");
            //当前状态处于唤醒状态，执行休眠
            int rc = groupMgr.SetSleepStatus(SensorSleepStatus::SENSOR_SLEEP, true);
            if (rc != 0) {//执行失败，将全部模块唤醒
                lastSetSleepTime_ = std::time(nullptr);
                SPDLOG_INFO("Set Xbus Sleep Failed.");
            } else {
                lastSetSleepTime_ = 0;
                sleepStatus_ = S_Status_Sleep;
                nConfig.SetSleepStatus(sleepStatus_);
                SPDLOG_INFO("Set Xbus Sleep Success.");
            }
        }

        //当前状态为休眠状态，收到北向采集数据，设置全部模块唤醒
        if (sleepStatus_ == S_Status_Sleep && curTime - lastNorthTime_ < checkIntervalTime_*60 &&
                curTime - lastSetSleepTime_ > checkIntervalTime_*60) {
            SPDLOG_ERROR("Set Xbus Awaken.");
            //当处于休眠状态，且收到采集。执行唤醒
            int rc = groupMgr.SetSleepStatus(SensorSleepStatus::SENSOR_AWAKEN, true);
            if (rc != 0) {
                lastSetSleepTime_ = std::time(nullptr);
                SPDLOG_ERROR("Set Xbus Awaken Failed.");
            } else {
                lastSetSleepTime_ = 0;
                sleepStatus_ = S_Status_Normal;
                nConfig.SetSleepStatus(sleepStatus_);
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

