#include <G3000Manager.h>
#include <iostream>
#include <spdlog/spdlog.h>
#include <thread>
#include <ConfigSystem.h>
#include <ConfigTime.h>
#include <UtilTime.h>
#include <ConfigGpio.h>
#include <ConfigGlobal.h>
#include <AlarmManager.h>
#include <Monitor/MetricManager.h>
#include <GroupManager.h>
#include <Exec.h>
#include <fcntl.h>
#include <unistd.h>
#include "../../Version/version.h"
#include <Shell.h>
#include <UtilString.h>
#include <vector>
#include <dirent.h>

#define XBAT_MAX_GROUP_NUM 16 //从0开始

using namespace Xbat::Config;
using namespace Xbat::Util;
namespace Xbat {

G3000Manager::G3000Manager() {
    auto &config = ConfigSystem::GetInstance();
    auto temp = config.GetTempThreshold();
    tempMax_ = std::get<0>(temp);
    tempMin_ = std::get<1>(temp);
    relayConfig_ = config.GetRelayConfig();

    auto cycleConfig = config.GetRelayCycleConfig();
    relayOnDuration_ = std::get<0>(cycleConfig);
    relayOffDuration_ = std::get<1>(cycleConfig);
    relayCycleStartTime_ = std::chrono::steady_clock::now();
    muteTimestamp_ = config.GetMuteTimestamp();
    relayMuted_ = config.GetRelayMuted();
    SPDLOG_INFO("relayMuted_:{0}", relayMuted_);
    relayCycleState_ = true; // 初始为 ON 状态

    if (!relayConfig_) {
        SetRelayStatus(0);
    }

    fdT1_ = -1;
    fdT2_ = -1;

    valueT1_ = -99999;
    valueT2_ = -99999;
    lastSyncTime_ = std::chrono::steady_clock::now();

    valuePushMax_ = ConfigGlobal::GetInstance().GetValuePushMax();

    OpenDevFile();

    InitTelemetry();
    //启动采集线程
    thread trdWork(&G3000Manager::workLoop, this);
    threads_.push_back(std::move(trdWork));
}

G3000Manager::~G3000Manager() {
    running_ = false;
    for(auto &item: threads_){
        if(item.joinable()){
            item.join();
        }
    }

    threads_.clear();
    SPDLOG_INFO("G3000Manager exit success");
}

G3000Manager &G3000Manager::GetInstance() {
    static G3000Manager mng;
    return mng;
}

tuple<float , float> G3000Manager::GetTempThreshold() {
    return {tempMax_, tempMin_};
}

int G3000Manager::SetTempThreshold(float t_max, float t_min) {
    tempMax_ = t_max;
    tempMin_ = t_min;
    auto &config = ConfigSystem::GetInstance();
    config.SetTempThreshold(tempMax_, tempMin_);
    return 0;
}

int G3000Manager::DelTempThreshold(){
    auto &config = ConfigSystem::GetInstance();
    config.DelTempThreshold();
    auto temp = config.GetTempThreshold();
    tempMax_ = std::get<0>(temp);
    tempMin_ = std::get<1>(temp);
    return 0;
}

int G3000Manager::GetRelayConfig() {
    return relayConfig_;
}

int G3000Manager::SetRelayConfig(int relay) {
    int relayLast = relayConfig_;
    relayConfig_ = relay;
    auto &config = ConfigSystem::GetInstance();
    config.SetRelayConfig(relayConfig_);

    if (relay == 0) {
        SetRelayStatus(0);
    }
    // 仅从 0→1 切换时清除静音，避免重复设置 1 时误清除
    if (relayLast == 0 && relay == 1) {
        if (relayMuted_) {
            relayMuted_ = false;
            config.SetRelayMuted(false);
            SPDLOG_INFO("relayMuted_ set false");
        }
    }
    return 0;
}

void G3000Manager::MuteRelayAlarm(int &pos, int64_t& tl) {
    SPDLOG_INFO("muterelayAlarm pos:{0} time:{1}", pos, tl);
    if(relayConfig_ == 0){
        return;
    }
    muteTimestamp_ = UtilTime::GetSystemTimeCount();
    relayMuted_ = true;
    SetRelayStatus(0);
    auto &config = ConfigSystem::GetInstance();
    config.SetMuteTimestamp(muteTimestamp_);
    config.SetRelayMuted(true);
}

int G3000Manager::GetMuteTimestamp() {
    return muteTimestamp_;
}

std::tuple<int, int> G3000Manager::GetRelayCycleConfig() {
    return {relayOnDuration_, relayOffDuration_};
}

int G3000Manager::SetRelayCycleConfig(int on_duration, int off_duration) {
    // 最小时长限制为 1 秒
    relayOnDuration_ = std::max(on_duration, 60);
    relayOffDuration_ = std::max(off_duration, 0);
    auto &config = ConfigSystem::GetInstance();
    config.SetRelayCycleConfig(relayOnDuration_, relayOffDuration_);
    // 重置循环计时
    relayCycleStartTime_ = std::chrono::steady_clock::now();
    relayCycleState_ = true;
    return 0;
}

int G3000Manager::GetRelayStatus() {
    int status = 0;
    if(0 != access("/proc/net/can",F_OK)){
        status = ConfigGpio::GetInstance().IN("Relay");
    }else{
        status = ConfigGpio::GetInstance().IN("DO1_OUT");
    }
    if (status < 0) status = 0;
    return status;
}

//in chinese product, Relay = do1
int G3000Manager::SetRelayStatus(int status) {
    auto& gpio = ConfigGpio::GetInstance();
    if(0 != access("/proc/net/can",F_OK)){
        if (gpio.IN("Relay_97") < 0) {
            return 1;
        }
        if (status) {
            gpio.OUT("Relay", 1);
            gpio.OUT("Relay_97", 0);
            gpio.OUT("Relay_98", 1);
            std::this_thread::sleep_for(20ms);
            gpio.OUT("Relay_98", 0);
        } else {
            gpio.OUT("Relay", 0);
            gpio.OUT("Relay_97", 0);
            gpio.OUT("Relay_98", 1);
            std::this_thread::sleep_for(20ms);
            gpio.OUT("Relay_98", 0);
        }
    }else{//set do1
        int val = status;
        if(0 != val){
            val = 1;
        }
        Config::IoBody do1{"DO1_OUT",val};
        vector<Config::IoBody> dos{do1};
        Config::ConfigGpio::GetInstance().Set(dos);
    }
    return 0;
}

json G3000Manager::GetSystemInfo() {
    json js;
    auto& sConfig = ConfigSystem::GetInstance();
    js["model"] = sConfig.GetSystemModel();

    string ver_file = "/opt/hw_ver.log";
    if(0 == access("/proc/net/can",F_OK)){
        ver_file = "/etc/type_version.txt";
    }
    // string cmd = "cat " + ver_file + " | grep FileSystemVersion |  awk -F \"\\\"\" '{print $2}'";
    string cmd = "cat " + ver_file + " | grep FileSystemVersion |  awk -F '\"' '{print $2}'";

    if (fw_version_ == "") {
        fw_version_ = Exec::Run(cmd.c_str());  //硬件版本
        if (fw_version_.find("V") != string::npos) {
            fw_version_ = fw_version_.substr(fw_version_.find("V"));
        } else {
            fw_version_ = "V1.0.7";
        }
    }
    js["fw_version"] = fw_version_;
    js["sys_version"] = tag_name;
    js["time"] = UtilTime::GetSystemTime();
    return js;
}

json G3000Manager::GetSystemTimeInfo() {
    json js;
    json jnl;
    auto& tConfig = ConfigTime::GetInstance();
    js["current_time"] = UtilTime::GetSystemTime();
    js["time_zone"] = tConfig.GetTimeZone();
    auto data = tConfig.GetTimeSyncInfo();
    js["time_server"] = std::get<0>(data);
    if (std::get<1>(data).size() > 0) {
        js["last_update_time"] = std::get<1>(data);
        js["update_status"] = std::get<2>(data);
    } else {
        js["last_update_time"] = jnl;
        js["update_status"] = jnl;
    }
    if (std::get<3>(data) == 1) {
        js["auto_update"] = true;
    } else {
        js["auto_update"] = false;
    }
    return js;
}

int G3000Manager::SetSystemTime(string time, int time_zone) {
    ConfigTime::GetInstance().SetTimeZone(time_zone);
    UtilTime::SetSysTime(time);
    return 0;
}

int G3000Manager::SetSystemTimeSync(string ip, int autoUpdate, int nowUpdate) {
    auto& tConfig = ConfigTime::GetInstance();
    tConfig.SetTimeSyncConfig(ip, autoUpdate);
    if(nowUpdate) {
    // if(true) {
        string strCmd = "/usr/bin/ntpdate -t 10 -b "+ ip + " 2>&1 && hwclock -uw";
        if(0 == access("/proc/net/can",F_OK)){
            strCmd = "/usr/bin/ntpdate -t 10 -b "+ ip + " 2>&1 && sudo hwclock -uw";
        }
        string result = Xbat::Util::Exec::Run(strCmd);
        SPDLOG_INFO("SyncTime:{0}", result.c_str());
        lastSyncTime_ = std::chrono::steady_clock::now();
        if (result.find("offset") != string::npos) {
            tConfig.SetTimeSyncUpdate(UtilTime::GetSystemTime(), 1);
        } else {
            tConfig.SetTimeSyncUpdate(UtilTime::GetSystemTime(), 0);
            return 1;
        }
    }
    return 0;
}

tuple<float, float, int> G3000Manager::GetEnvData() {
    return {valueT1_, valueT2_, GetRelayStatus()};
}

void G3000Manager::workLoop() {
    while (running_) {
        MeasureT();
        SyncTime();

        if (AlarmManager::GetInstance().GetAlarmSize()){
            // 检查是否有新告警：遍历告警列表，如果有告警的 alarmTime_ > muteTimestamp_，则取消静音
            if (relayMuted_) {
                std::list<std::shared_ptr<AlarmInfo>> alarmList;
                AlarmManager::GetInstance().GetRealTimeAlarm(XBAT_MAX_GROUP_NUM, alarmList);
                for (const auto& alarm : alarmList) {
                    if (alarm->alarmTime_ > muteTimestamp_) {
                        relayMuted_ = false;
                        SPDLOG_INFO("relayMuted_ set false in alarm muteTimestamp_:{0}", muteTimestamp_);
                        SPDLOG_INFO(" alarm port:{0} addr:{1} value:{2} time:{3}", alarm->port_, alarm->addr_, alarm->alarmValue_, alarm->alarmTime_);
                        ConfigSystem::GetInstance().SetRelayMuted(false);
                        relayCycleState_ = true;
                        relayCycleStartTime_ = std::chrono::steady_clock::now();
                        break;
                    }
                }
            }

            if (relayConfig_ && !relayMuted_) {
                if (relayOffDuration_ <= 0) {
                    // OFF 时长为 0，继电器常开
                    SetRelayStatus(1);
                } else {
                    // 实现循环继电器控制：根据 on/off duration (秒) 交替切换继电器状态
                    auto now = std::chrono::steady_clock::now();
                    auto elapsed = std::chrono::duration_cast<std::chrono::seconds>(now - relayCycleStartTime_).count();

                    if (relayCycleState_) {
                        if (elapsed >= relayOnDuration_) {
                            SetRelayStatus(0);
                            relayCycleState_ = false;
                            relayCycleStartTime_ = now;
                            relayOffStartTime_ = UtilTime::GetSystemTimeCount();
                        } else {
                            SetRelayStatus(1);
                        }
                    } else {
                        // OFF阶段检查是否有新告警，有则立即切回ON
                        std::list<std::shared_ptr<AlarmInfo>> offAlarmList;
                        AlarmManager::GetInstance().GetRealTimeAlarm(XBAT_MAX_GROUP_NUM, offAlarmList);
                        bool hasNewAlarm = false;
                        for (const auto& alarm : offAlarmList) {
                            if (alarm->alarmTime_ > relayOffStartTime_) {
                                hasNewAlarm = true;
                                break;
                            }
                        }
                        if (hasNewAlarm || elapsed >= relayOffDuration_) {
                            SetRelayStatus(1);
                            relayCycleState_ = true;
                            relayCycleStartTime_ = now;
                        } else {
                            SetRelayStatus(0);
                        }
                    }
                }
            }
            if(0 != access("/proc/net/can",F_OK)){
                auto& gpio = ConfigGpio::GetInstance();
                gpio.OUT("Alarm_173", 0);
            }
        }else{
            if (relayConfig_) {
                SetRelayStatus(0);
                // 重置循环状态，以便下次告警时从 ON 开始
                relayCycleState_ = true;
                relayCycleStartTime_ = std::chrono::steady_clock::now();
            }
            // 告警清除后，重置静音状态，下次告警时继电器可正常工作
            if (relayMuted_) {
                relayMuted_ = false;
                SPDLOG_INFO("relayMuted_ set false in alarm clear");
                ConfigSystem::GetInstance().SetRelayMuted(false);
            }
            if(0 != access("/proc/net/can",F_OK)){
                auto& gpio = ConfigGpio::GetInstance();
                gpio.OUT("Alarm_173", 1);
            }
        }

        UpdateMetric(0);
        std::this_thread::sleep_for(1000ms);
    }
}

void G3000Manager::OpenDevFile() {
    //查找温度w1总线设备
    int fd = open("/sys/bus/w1/devices/w1_bus_master1/w1_master_slaves", O_RDONLY);
    if (fd >= 0) {
        char buffer[64] = {0};
        read(fd, buffer, 64);
        string str = buffer;
        str = str.substr(0, str.find("\n"));
        string name = "/sys/bus/w1/devices/w1_bus_master1/" + str + "/w1_slave";
        fdT1_ = open(name.c_str(), O_RDONLY);
        if (fdT1_ < 0) {
            SPDLOG_ERROR("Open T1 file error, path:{0}", name.c_str());
        }
        close(fd);
    }
    //查找温度w2总线设备
    fd = open("/sys/bus/w1/devices/w1_bus_master2/w1_master_slaves", O_RDONLY);
    if (fd >= 0) {
        char buffer[64] = {0};
        read(fd, buffer, 64);
        string str = buffer;
        str = str.substr(0, str.find("\n"));
        string name = "/sys/bus/w1/devices/w1_bus_master2/" + str + "/w1_slave";
        fdT2_ = open(name.c_str(), O_RDONLY);
        if (fdT2_ < 0) {
            SPDLOG_ERROR("Open T2 file error, path:{0}", name.c_str());
        }
        close(fd);
    }
}
//采集温湿度计
void G3000Manager::MeasureT() {
    char buffer[128] = {0};
    if (fdT1_ > 0) {
        int length = read(fdT1_, buffer, 128);
        lseek(fdT1_, 0, SEEK_SET);
        string str = buffer;
        if (str.rfind("=") != string::npos) {
            int temp = stoi(str.substr(str.rfind("=")+1));
            valueT1_ = temp * 0.001;
        }
    }

    if (fdT2_ > 0) {
        memset(buffer, 0, 128);
        int length = read(fdT2_, buffer, 128);
        lseek(fdT2_, 0, SEEK_SET);
        string str = string(buffer, length);
        if (str.rfind("=") != string::npos) {
            int temp = stoi(str.substr(str.rfind("=") + 1));
            valueT2_ = temp * 0.001;
        }
    }

    if (tempMax_ > -100) {
        if (valueT1_ > tempMax_) {
            auto alarm = make_shared<AlarmInfo>(-1, 1, XBAT_MAX_GROUP_NUM, 1, ALARM_T_ENV_TOO_LARGE, valueT1_);
            AlarmManager::GetInstance().AddAlarm(alarm);
        } else {
            AlarmManager::GetInstance().ResAlarm(-1, 1, ALARM_T_ENV_TOO_LARGE);
        }

        if (valueT2_ > tempMax_) {
            auto alarm = make_shared<AlarmInfo>(-1, 2, XBAT_MAX_GROUP_NUM, 2, ALARM_T_ENV_TOO_LARGE, valueT2_);
            AlarmManager::GetInstance().AddAlarm(alarm);
        } else {
            AlarmManager::GetInstance().ResAlarm(-1, 2, ALARM_T_ENV_TOO_LARGE);
        }
    }
    if (tempMin_ > -100) {
        // -99999.0 Xbat::BAT_FLOAT_MIN
        if (valueT1_ < tempMin_ && valueT1_ > -99999.0) {
            auto alarm = make_shared<AlarmInfo>(-1, 1, XBAT_MAX_GROUP_NUM, 1, ALARM_T_ENV_TOO_SMALL, valueT1_);
            AlarmManager::GetInstance().AddAlarm(alarm);
        } else {
            AlarmManager::GetInstance().ResAlarm(-1, 1, ALARM_T_ENV_TOO_SMALL);
        }

        if (valueT2_ < tempMin_ && valueT2_ > -99999.0) {
            auto alarm = make_shared<AlarmInfo>(-1, 2, XBAT_MAX_GROUP_NUM, 2, ALARM_T_ENV_TOO_SMALL, valueT2_);
            AlarmManager::GetInstance().AddAlarm(alarm);
        } else {
            AlarmManager::GetInstance().ResAlarm(-1, 2, ALARM_T_ENV_TOO_SMALL);
        }
    }
}

int G3000Manager::SyncTime() {
    //获取时间配置，查看是否需要在线程中执行时间同步任务
    auto& config = ConfigTime::GetInstance();
    auto data = config.GetTimeSyncInfo();
    int auto_status = std::get<3>(data);
    if (auto_status == 0) {
        return 0;
    }
    string timeServer = std::get<0>(data);
    if (timeServer.empty()) {
        return 0;
    }
    int timeSync = std::get<4>(data);
    auto curTime =  std::chrono::steady_clock::now();
    auto dataDuration = std::chrono::duration_cast<std::chrono::seconds>(curTime - lastSyncTime_).count();
    if (dataDuration > timeSync || dataDuration < 0) {
        string strCmd = "/usr/bin/ntpdate -t 10 -b "+ timeServer + " 2>&1 && hwclock -uw";
        if(0 == access("/proc/net/can",F_OK)){
            strCmd = "/usr/bin/ntpdate -t 10 -b "+ timeServer + " 2>&1 && sudo hwclock -uw";
        }
        string result = Xbat::Util::Exec::Run(strCmd);
        SPDLOG_INFO("SyncTime:{0}", result.c_str());
        lastSyncTime_ = curTime;
        if (result.find("offset") != string::npos) {
            config.SetTimeSyncUpdate(UtilTime::GetSystemTime(), 1);
        } else {
            config.SetTimeSyncUpdate(UtilTime::GetSystemTime(), 0);
            return 1;
        }
    }
    return 0;
}

void G3000Manager::InitTelemetry() {
    string pid = "0_" + to_string(XBAT_MAX_GROUP_NUM+1);
    auto telem = std::make_shared<Telemetry>("project_root", pid, "XBM-G3000",
                                             [&]() -> shared_ptr<Metric> {
                                                 return make_shared<Metric>(1);
                                             });
    telem->SetBordType("2.4.9.1.1.3.8");
    mpTelemetry_[pid] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);

    AddTelemetry(pid, "1_1_0", "电池容量", "float", "%", [&]() -> shared_ptr<Metric> {
        float capacity = std::get<0>(GroupManager::GetInstance().GetRemainVolumeAndTime());
        return make_shared<Metric>(capacity, 1); });
    AddTelemetry(pid, "1_2_0", "剩余时间", "int", "min", [&]() -> shared_ptr<Metric> {
        int iTime = std::get<1>(GroupManager::GetInstance().GetRemainVolumeAndTime());
        return make_shared<Metric>(iTime, 1); });
    AddTelemetry(pid, "1_3_0", "环境温度1", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(valueT1_, 1); });
    AddTelemetry(pid, "1_4_0", "环境温度2", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(valueT2_, 1); });
    AddTelemetry(pid, "2_1_0", "电池巡检仪故障", "int", "", [&]() -> shared_ptr<Metric> {
        int rc = AlarmManager::GetInstance().GetAlarmSize() > 0 ? 1 : 0;
        return make_shared<Metric>(rc, 1); });
    AddTelemetry(pid, "2_2_0", "继电器状态", "int", "", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetRelayStatus(), 1); });// modbus测点
    AddTelemetry(pid, "2_3_0", "通讯状态", "int", "", [&]() -> shared_ptr<Metric> {
        int alarm = AlarmManager::GetInstance().GetAlarmSize(AlarmType::ALARM_BAT_COMMUNICATION_EXCEPTION);
        alarm = alarm > 0 ? 1 : 0;
        return make_shared<Metric>(alarm, 1); });//snmp 测点
    AddTelemetry(pid, "2_4_0", "报警状态", "int", "", [&]() -> shared_ptr<Metric> {
        int alarm = AlarmManager::GetInstance().GetAlarmSize();
        alarm = alarm > 0 ? 1 : 0;
        return make_shared<Metric>(alarm, 1); });//snmp 测点

    AddTelemetry(pid, "2_5_0", "环境温度1告警状态", "int", "", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(GetTempAlarmStatus(1), 1); });

    AddTelemetry(pid, "2_6_0", "环境温度2告警状态", "int", "", [&]() -> shared_ptr<Metric> {
        return make_shared<Metric>(GetTempAlarmStatus(2), 1); });

    AddTelemetry(pid, "3_1_0", "环境温度上限", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(tempMax_, 1); },
            [&](string args) -> int {
        float fv = atof(args.c_str());
        if (tempMin_ > -100 && fv < tempMin_) return -1;
        SetTempThreshold(fv, tempMin_);
        return 0;
    });
    AddTelemetry(pid, "3_2_0", "环境温度下限", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(tempMin_, 1); },
            [&](string args) -> int {
        float fv = atof(args.c_str());
        if (tempMax_ > -100 && fv > tempMax_) return -1;
        SetTempThreshold(tempMax_, fv);
        return 0;
    });
}

int G3000Manager::GetTempAlarmStatus(int addr) {
    int iv = 0;
    int alarm = AlarmManager::GetInstance().GetAlarmSize(-1, addr, ALARM_T_ENV_TOO_LARGE);
    iv = alarm > 0 ? 1 : iv;
    alarm = AlarmManager::GetInstance().GetAlarmSize(-1, addr, ALARM_T_ENV_TOO_SMALL);
    iv = alarm > 0 ? 2 : iv;
    return iv;
}

void G3000Manager::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                                function<shared_ptr<Metric>()> getter) {
    auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter);
    mpTelemetry_[id] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);
}

void G3000Manager::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                         function<shared_ptr<Metric>()> getter, function<int(string)> setter) {
    auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter, setter);
    mpTelemetry_[id] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);
}

void G3000Manager::UpdateMetric(int mod) {
    for (auto tele : mpTelemetry_) {
        std::shared_ptr<Metric> m = nullptr;
        if (mod == 0) {
            m = tele.second->GetterMetric(3);
        } else {
            m = tele.second->GetterMetric();
        }
        if (m != nullptr) {
            MetricManager::GetInstance().AddMetric(m);
        }
    }
}

void G3000Manager::RestoreFactory() {
    auto rebootHandler = [&]() {
        string curDir = ConfigSystem::GetInstance().CurrentDir();
        string filePath = curDir + "/Config";
        system(string("rm -rf " + filePath).c_str());

        filePath = ConfigSystem::GetInstance().GetAlarmFilePath();
        system(string("rm -rf " + filePath).c_str());

        filePath = ConfigSystem::GetInstance().GetHistoryFilePath();
        system(string("rm -rf " + filePath).c_str());

        filePath = ConfigGlobal::GetInstance().GetGroupParamFilePath();
        system(string("rm -rf " + filePath).c_str());

        SPDLOG_ERROR("start restore");
        if(0 == access("/proc/net/can",F_OK)){
            system("sudo reboot");
        }else{
            system("reboot");
        }
    };
    std::thread rebootThread(rebootHandler);
    rebootThread.join();
}

tuple<string , string> G3000Manager::GetVersion(){
    //cn
    string swVer = tag_name;
    if(0 == access("/proc/net/can",F_OK)){
        if (fw_version_ == "") {
            fw_version_ = Exec::Run("cat /etc/type_version.txt | grep FileSystemVersion | awk '{print $2}'");  //硬件版本
            if (fw_version_.find("V") != string::npos) {
                fw_version_ = fw_version_.substr(fw_version_.find("V"));
            } else {
                fw_version_ = "V1.0.7";
            }
        }
        if (swVer.find("V") != string::npos) {
            swVer = swVer.substr(swVer.find("V"));
        }
    }

    return {fw_version_,swVer};
}


// void handleGroupList(request& req, response& res) {
//     json jsData;
//     json listJson = json::array();

//     //调用GroupManager获取对应组，然后调用接口获取
//     GroupManager& groupMgr = GroupManager::GetInstance();
//     for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
//         auto group = groupMgr.GetGroup(i);
//         if (group) {
//             auto js = group->GetInfo();
//             listJson.push_back(js);
//         }
//     }
//     json rJson;
//     jsData["list"] = listJson;
//     rJson["data"] = jsData;
//     rJson["error_code"] = "00";
//     rJson["error_msg"] = "Succeed";
//     res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
// }


static string formatBlockSize(const string &src, const string &sUnit) {
  string rtn;
  float fSrc = atol(src.c_str());
  if (sUnit == "G") {
    rtn = to_string(fSrc / 1024 / 1024);
    rtn = rtn.substr(0, rtn.find(".") + 3) + "G";
  } else if (sUnit == "M") {
    rtn = to_string(fSrc / 1024);
    rtn = rtn.substr(0, rtn.find(".") + 3) + "M";
  }
  return rtn;
}

// json G3000Manager::GetStorageInfo() {
//     json js;
//     json jsarray = json::array();
//     string result = "";
//     Shell::ExecCmdWithResultOriginal("df -k", result);

//     vector<string> lineStr;
//     lineStr = UtilString::splitString(result, "\n");

//     for (string &line : lineStr) {
//         vector<string> tempV = UtilString::splitString(line, " ");
//         if (tempV.size() >= 6) {
//             if (tempV[5].find("/home") != string::npos) {
//                 json js;
//                 js["name"] = "home";
//                 js["description"] = "Disk";
//                 js["size"] = formatBlockSize(tempV[1], "M");
//                 js["used"] = formatBlockSize(tempV[2], "M");
//                 js["avaliable"] = formatBlockSize(tempV[3], "M");
//                 jsarray.push_back(js);
//             }

//             if (tempV[5].find("/media") != string::npos) {
//                 json js;
//                 js["name"] = "mnt";
//                 js["description"] = "TF Card";
//                 js["size"] = formatBlockSize(tempV[1], "M");
//                 js["used"] = formatBlockSize(tempV[2], "M");
//                 js["avaliable"] = formatBlockSize(tempV[3], "M");
//                 jsarray.push_back(js);
//             }
//         }
//     }
//     js["blocks"] = jsarray;
//     return js;
// }

json G3000Manager::GetStorageInfo() {
    json js;
    json jsarray = json::array();
    string result = "";
    Shell::ExecCmdWithResultOriginal("df -k", result);

    vector<string> lineStr;
    lineStr = UtilString::splitString(result, "\n");
    float tf_sall = 0;
    float tf_suse = 0;
    float tf_savi = 0;
    for (string &line : lineStr) {
        vector<string> tempV = UtilString::splitString(line, " ");
        if (tempV.size() >= 6) {
            if (tempV[5].find("/home") != string::npos) {
                json js;
                js["name"] = "home";
                js["description"] = "Disk";
                js["size"] = formatBlockSize(tempV[1], "M");
                js["used"] = formatBlockSize(tempV[2], "M");
                js["avaliable"] = formatBlockSize(tempV[3], "M");
                jsarray.push_back(js);
            }

            if (tempV[5].find("/media") != string::npos) {
                tf_sall = std::stof(tempV[1]);
                tf_suse = std::stof(tempV[2]);
                tf_savi = std::stof(tempV[3]);
            }
        }
    }

    string cmd_ret = "";
    Shell::ExecCmdWithResultOriginal("cat /sys/block/mmcblk0/size", cmd_ret);
    SPDLOG_DEBUG("v3 cmd_ret:{0}", cmd_ret);
    int pos = cmd_ret.find_first_of("\n");
    string cmd_value = cmd_ret.substr(0,pos);
    SPDLOG_DEBUG("cmd_value:{0} len:{1}", cmd_value, cmd_value.length());

    if((0 != cmd_value.length()) &&( string::npos == cmd_value.find_first_not_of("0123456789")) ){
        json js;
        js["name"] = "mnt";
        js["description"] = "TF Card";

        float size_b = std::stof(cmd_ret);
        float size_m = size_b / 2048;
        float size_g = size_m / 1024;
        SPDLOG_DEBUG("st size_m:{0} size_g:{1}", size_m, size_g);
        float tf_savi_m =  tf_savi / 1024;
        float tf_savi_g = tf_savi_m / 1024;

        if(size_g >1.0){
            js["size"] = fmt::format("{:.{}f}", size_g, 3) + "G";
            js["avaliable"] = fmt::format("{:.{}f}", tf_savi_g, 3) + "G";
            float used = size_g - tf_savi_g;
            js["used"] = fmt::format("{:.{}f}", used, 3) + "G";
        }else{
            js["size"] = fmt::format("{:.{}f}", size_m, 3) + "M";
            js["avaliable"] = fmt::format("{:.{}f}", tf_savi_m, 3) + "M";
            float used = size_m - tf_savi_m;
            js["used"] = fmt::format("{:.{}f}", used, 3) + "M";
        }
        jsarray.push_back(js);
    }else{
        string str = "Disk";
        ConfigSystem::GetInstance().SetHistoryPos(str);
        SPDLOG_DEBUG("tf card illegal");
    }
    js["blocks"] = jsarray;
    return js;
}

string G3000Manager::StorageFormat() {
    std::vector<std::string> files;
    struct dirent *diread;

    DIR* dir= opendir("/dev");
    if(dir != nullptr){
        while((diread = readdir(dir)) != nullptr){
            string f_n = diread->d_name;
            if(string::npos != f_n.find("mmcblk0")){
                files.push_back("/dev/" + f_n);
            }
        }
        closedir(dir);
    }

    std::sort(files.begin(), files.end(),[](std::string const& a, std::string const& b){
    return a > b;
    });

    for(auto & file : files){
        string umount_cmd = "umount -l "+ file +" 2>&1";
        string result = Xbat::Util::Exec::RunRet(umount_cmd);
        SPDLOG_DEBUG(" ------0 umount:{0}", umount_cmd);
    }

    string cmd_ret = "";
    Shell::ExecCmdWithResultOriginal("cat /sys/block/mmcblk0/size", cmd_ret);
    int pos = cmd_ret.find_first_of("\n");
    string cmd_value = cmd_ret.substr(0,pos);
    float size_g = 0;
    if(string::npos == cmd_value.find_first_not_of("0123456789") ){
        float size_b = std::stof(cmd_ret);
        size_g = size_b / 2048 / 1024;
    }
    int tm_wait = size_g * 600; // 600 = 0.6 * 1000
    string mkfs_cmd = "sudo mkfs.ext4 -F /dev/mmcblk0 2>&1";
    system(mkfs_cmd.c_str());

    std::this_thread::sleep_for(std::chrono::milliseconds(tm_wait));

    string mkdir_cmd = "mkdir -p /media/mmcblk0 2>&1";
    string result = Xbat::Util::Exec::RunRet(mkdir_cmd);

    string mount_cmd = "mount /dev/mmcblk0 /media/mmcblk0 2>&1";
    result = Xbat::Util::Exec::RunRet(mount_cmd);
     if(!result.empty()){
        return result;
    }

    string chown_cmd = "chown xbrother:xbrother /media/mmcblk0";
    Xbat::Util::Exec::RunRet(chown_cmd);

    return result;
}

}

