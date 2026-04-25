#include <ConfigSystem.h>
#include <UtilTime.h>
#include <unistd.h>
#include <sys/stat.h>

using namespace Xbat::Util;

namespace Xbat {
namespace Config {

ConfigSystem::ConfigSystem() {
    PeelFile("system.toml");
    fullPath_ = CurrentDir() + "/Config/system.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigSystem::~ConfigSystem() {}

ConfigSystem &ConfigSystem::GetInstance() {
    static ConfigSystem cfgGroup;
    return cfgGroup;
}

string ConfigSystem::GetSystemModel() {
    return tableToml_["G3000"]["model"].value_or("XBM-G3000");
}

string ConfigSystem::GetSystemVersion() {
    return tableToml_["G3000"]["fw_version"].value_or("XBM_GATE_V3100");
}

tuple<float, float> ConfigSystem::GetTempThreshold() {
    float t_max = tableToml_["G3000"]["temp_max"].value_or(-9999.0f);
    float t_min = tableToml_["G3000"]["temp_min"].value_or(-9999.0f);
    return {t_max, t_min};
}

int ConfigSystem::SetTempThreshold(float t_max, float t_min) {
    auto info = tableToml_["G3000"].as_table();
    if (info) {
        info->insert_or_assign("temp_max", t_max);
        info->insert_or_assign("temp_min", t_min);
        FileChange();
        Save();
    }
    return 0;
}

int ConfigSystem::DelTempThreshold() {
    auto info = tableToml_["G3000"].as_table();
    if (info) {
        info->erase("temp_max");
        info->erase("temp_min");
        FileChange();
        Save();
    }
    return 0;
}

int ConfigSystem::GetRelayConfig() {
    return tableToml_["G3000"]["relay"].value_or(0);
}

int ConfigSystem::SetRelayConfig(int relay) {
    auto info = tableToml_["G3000"].as_table();
    if (info) {
        info->insert_or_assign("relay", relay);
        FileChange();
        Save();
    }
    return 0;
}

std::tuple<int, int> ConfigSystem::GetRelayCycleConfig() {
    int on_duration = tableToml_["G3000"]["relay_on_duration"].value_or(60);    // 默认 60秒 (1分钟)
    int off_duration = tableToml_["G3000"]["relay_off_duration"].value_or(0); // 默认 86400秒 (24小时)
    return {on_duration, off_duration};
}

int ConfigSystem::SetRelayCycleConfig(int on_duration, int off_duration) {
    auto info = tableToml_["G3000"].as_table();
    if (info) {
        info->insert_or_assign("relay_on_duration", on_duration);
        info->insert_or_assign("relay_off_duration", off_duration);
        FileChange();
        Save();
    }
    return 0;
}

int ConfigSystem::GetMuteTimestamp() {
    return tableToml_["G3000"]["mute_timestamp"].value_or(0);
}

int ConfigSystem::SetMuteTimestamp(int timestamp) {
    auto info = tableToml_["G3000"].as_table();
    if (info) {
        info->insert_or_assign("mute_timestamp", timestamp);
        FileChange();
        Save();
    }
    return 0;
}

bool ConfigSystem::GetRelayMuted() {
    return tableToml_["G3000"]["relay_muted"].value_or(false);
}

int ConfigSystem::SetRelayMuted(bool muted) {
    auto info = tableToml_["G3000"].as_table();
    if (info) {
        info->insert_or_assign("relay_muted", muted);
        FileChange();
        Save();
    }
    return 0;
}

int ConfigSystem::GetWhiteListNum() {
    auto arr =  tableToml_["whitelist"].as_array();
    if (arr != nullptr) {
        return arr->size();
    }
    return 0;
}

tuple<string, string> ConfigSystem::GetWhiteList(int index) {
    string start_ip = tableToml_["whitelist"][index]["start_ip"].value_or("");
    string end_ip = tableToml_["whitelist"][index]["end_ip"].value_or("");
    return {start_ip , end_ip};
}

int ConfigSystem::AddWhiteList(string start_ip, string end_ip) {
    toml::array* arr = tableToml_["whitelist"].as_array();
    if (!arr) {
        toml::array at;
        tableToml_.insert_or_assign("whitelist", std::move(at));
        arr = tableToml_["whitelist"].as_array();
        if (!arr) {
            return -1;
        }
    }

    auto w = arr->begin();
    for (; w != arr->end(); w++) {
        string s_ip = (*(w->as_table()))["start_ip"].value_or("");
        string e_ip = (*(w->as_table()))["end_ip"].value_or("");
        if (s_ip == start_ip && e_ip == end_ip) {
            return 0;
        }
    }

    toml::table wIp;
    wIp.insert_or_assign("start_ip", start_ip);
    wIp.insert_or_assign("end_ip", end_ip);
    wIp.is_inline(true);
    arr->push_back(wIp);
    FileChange();
    Save();
    return 0;
}

int ConfigSystem::ModWhiteList(string new_sIp, string new_eIp, string old_sIp, string old_eIp) {
    toml::array* arr = tableToml_["whitelist"].as_array();
    if (!arr) {
        return -1;
    }

    auto wIp = arr->begin();
    for (; wIp != arr->end(); wIp++) {
        string s_ip = (*(wIp->as_table()))["start_ip"].value_or("");
        string e_ip = (*(wIp->as_table()))["end_ip"].value_or("");
        if (s_ip == old_sIp && e_ip == old_eIp) {
            auto info = wIp->as_table();
            if (info) {
                info->insert_or_assign("start_ip", new_sIp);
                info->insert_or_assign("end_ip", new_eIp);
            }
            break;
        }
    }
    FileChange();
    Save();
    return 0;
}

int ConfigSystem::DelWhiteList(string start_ip, string end_ip) {
    toml::array* arr = tableToml_["whitelist"].as_array();
    if (!arr) {
        return -1;
    }

    auto wIp = arr->begin();
    for (; wIp != arr->end(); wIp++) {
        string s_ip = (*(wIp->as_table()))["start_ip"].value_or("");
        string e_ip = (*(wIp->as_table()))["end_ip"].value_or("");
        if (s_ip == start_ip && e_ip == end_ip) {
            arr->erase(wIp);
            break;
        }
    }
    FileChange();
    Save();
    return 0;
}

int ConfigSystem::DelAllWhiteList(){
    toml::array* arr = tableToml_["whitelist"].as_array();
    if (!arr) {
        return -1;
    }

    arr->clear();
    FileChange();
    Save();
    return 0;
}

int ConfigSystem::CheckHostIp(string ip) {
    //获取白名单，验证ip是否在白名单范围
    toml::array* arr = tableToml_["whitelist"].as_array();
    if (!arr || arr->size() == 0) {//无白名单数据，不做限制
        return 0;
    }

    auto wIp = arr->begin();
    for (; wIp != arr->end(); wIp++) {
        string s_ip = (*(wIp->as_table()))["start_ip"].value_or("");
        string e_ip = (*(wIp->as_table()))["end_ip"].value_or("");
        if (e_ip.size() == 0) {
            e_ip = s_ip;
        }

        auto getIpInt = [=] (string strIp) {
            char tempIp[20];
            memset(tempIp, 0, 20);
            memcpy(tempIp, strIp.c_str(), strIp.size());
            char* next_token = NULL;
            char* ch1 = strtok_r(tempIp, ".", &next_token);
            char* ch2 = strtok_r(nullptr, ".", &next_token);
            char* ch3 = strtok_r(nullptr, ".", &next_token);
            char* ch4 = strtok_r(nullptr, ".", &next_token);
            if (ch1== nullptr || ch2== nullptr || ch3== nullptr || ch4== nullptr) {
                return (unsigned int)0;
            }
            unsigned int a = stoi(ch1);
            unsigned int b = stoi(ch2);
            unsigned int c = stoi(ch3);
            unsigned int d = stoi(ch4);
            return a*256*256*256 + b*256*256 + c*256 + d;
        };

        unsigned long lDesIp = getIpInt(ip);
        unsigned long lBegin = getIpInt(s_ip);
        unsigned long lEnd = getIpInt(e_ip);
        if ((lDesIp>=lBegin) && (lDesIp<=lEnd)) {
            return 0;
        }
    }
    return -1;
}

int ConfigSystem::GetAlarmLightTime() {
    return tableToml_["alarm"]["lightTime"].value_or(30);
}

int ConfigSystem::GetAlarmSaveTime() {
    return tableToml_["alarm"]["saveTime"].value_or(900);
}

int ConfigSystem::GetDischargeSaveTime() {
    return tableToml_["discharge"]["saveTime"].value_or(900);
}

int ConfigSystem::GetRTestRecordSaveTime() {
    return tableToml_["rtestrecord"]["saveTime"].value_or(900);
}

string ConfigSystem::GetAlarmFilePath() {
    string path = tableToml_["alarm"]["filePtah"].value_or("");
    if (path == "") {
        path = CurrentDir() + "/Data/AlarmData/";
    }

    if (access(path.c_str(), F_OK) != 0) {
        string cmd = "mkdir -p " + path;
        system(cmd.c_str());
        chmod(path.c_str(), 0750);
        chmod((CurrentDir() + "/Data").c_str(), 0750);
    }

    //旧版本数据路径变更，此处将路径移动到默认路径下
    if (access("/xbrother/app/xbat/AlarmData", F_OK) == 0) {
        string cmd = "mv /xbrother/app/xbat/AlarmData/* " + path;
        system(cmd.c_str());
        cmd = "rm -rf /xbrother/app/xbat/AlarmData";
        system(cmd.c_str());
    }

    return path;
}

string ConfigSystem::GetDischargeFilePath() {
    string path = tableToml_["discharge"]["filePtah"].value_or("");
    if (path == "") {
        path = CurrentDir() + "Data/DischargeRecord/";
    }

    if (access(path.c_str(), F_OK) != 0) {
        string cmd = "mkdir -p " + path;
        system(cmd.c_str());
    }

    //旧版本无放电记录功能,可不处理
    //旧版本数据路径变更，此处将路径移动到默认路径下
    // if (access("/xbrother/app/xbat/AlarmData", F_OK) == 0) {
    //     string cmd = "mv /xbrother/app/xbat/AlarmData/* " + path;
    //     system(cmd.c_str());
    //     cmd = "rm -rf /xbrother/app/xbat/AlarmData";
    //     system(cmd.c_str());
    // }

    return path;
}

string ConfigSystem::GetCapCheckFilePath() {
    string path = tableToml_["capcheck"]["filePtah"].value_or("");
    if (path == "") {
        path = CurrentDir() + "Data/CapcheckRecord/";
    }

    if (access(path.c_str(), F_OK) != 0) {
        string cmd = "mkdir -p " + path;
        system(cmd.c_str());
    }

    return path;
}

// string ConfigSystem::GetOpLogFilePath() {
//     string path = tableToml_["oplog"]["filePtah"].value_or("");
//     if (path == "") {
//         path = CurrentDir() + "Data/OpLog/";
//     }

//     if (access(path.c_str(), F_OK) != 0) {
//         string cmd = "mkdir -p " + path;
//         system(cmd.c_str());
//     }

//     return path;
// }

string ConfigSystem::GetOpLogFilePath() {
    string path = tableToml_["oplog"]["filePtah"].value_or("");
    string path_pre = CurrentDir();
    if("TF" == GetHistoryPos()){
        path_pre = "/media/mmcblk0";
        if(0 == access("/proc/net/can",F_OK)){
            string cmd = "sudo chown xbrother:xbrother /media/mmcblk0";
            system(cmd.c_str());
        }
    }
    if (path == "") {
        path = path_pre + "/Data/OpLog/";
    }

    if (access(path.c_str(), F_OK) != 0) {
        string cmd = "mkdir -p " + path;
        system(cmd.c_str());
        chmod(path.c_str(), 0750);
        // chmod((path_pre + "/Data").c_str(), 0750);
    }
    return path;
}

int ConfigSystem::GetOpLogDays(){
    return tableToml_["oplog"]["days"].value_or(360);
}

string ConfigSystem::GetRTestRecordFilePath() {
    string path = tableToml_["rtestrecord"]["filePtah"].value_or("");
    if (path == "") {
        path = CurrentDir() + "Data/RTestRecord/";
    }

    if (access(path.c_str(), F_OK) != 0) {
        string cmd = "mkdir -p " + path;
        system(cmd.c_str());
    }

    return path;
}

int ConfigSystem::SetAlarmLightTime(int time) {
    auto info = tableToml_["alarm"].as_table();
    if (info) {
        info->insert_or_assign("lightTime", time);
        FileChange();
        Save();
    }
    return 0;
}

tuple<int, int, int> ConfigSystem::GetHistoryInfo() {
    int status = tableToml_["history"]["status"].value_or(1);
    int PeriodTime = tableToml_["history"]["PeriodTime"].value_or(900);
    int DCPeriodTime = tableToml_["history"]["DCPeriodTime"].value_or(10);
    return {status, PeriodTime, DCPeriodTime};
}

void ConfigSystem::SetHistoryInfo(int ch_t, int dis_t, string &p){
    auto info = tableToml_["history"].as_table();
    if (info) {
        info->insert_or_assign("PeriodTime", ch_t);
        info->insert_or_assign("DCPeriodTime", dis_t);
        info->insert_or_assign("pos", p);
        FileChange();
        Save();
        h_flag = true;
    }
}

void ConfigSystem::SetHistoryPos(string &pos){
    auto info = tableToml_["history"].as_table();
    if (info) {
        info->insert_or_assign("pos", pos);
        FileChange();
        Save();
    }
}

string ConfigSystem::GetHistoryPos(){
    return tableToml_["history"]["pos"].value_or("Disk");
}

bool ConfigSystem::GetHistoryFlag(){
    return h_flag;
}
void ConfigSystem::SetHistoryFlag(bool flag){
    h_flag = flag;
}

string ConfigSystem::GetHistoryFilePath() {
    string path = tableToml_["history"]["path"].value_or("");
    string path_pre = CurrentDir();
    if("TF" == GetHistoryPos()){
        path_pre = "/media/mmcblk0";
        if(0 == access("/proc/net/can",F_OK)){
            string cmd = "sudo chown xbrother:xbrother /media/mmcblk0";
            system(cmd.c_str());
        }
    }
    if (path == "") {
        path = path_pre + "/Data/HistoryData";
    }

    if (access(path.c_str(), F_OK) != 0) {
        string cmd = "mkdir -p " + path;
        system(cmd.c_str());
        chmod(path.c_str(), 0750);
        chmod((path_pre + "/Data").c_str(), 0750);
    }

    //旧版本数据路径变更，此处将路径移动到默认路径下
    if (access("/xbrother/app/xbat/HistoryData", F_OK) == 0) {
        string cmd = "mv /xbrother/app/xbat/HistoryData/* " + path;
        system(cmd.c_str());
        cmd = "rm -rf /xbrother/app/xbat/HistoryData";
        system(cmd.c_str());
    }
    return path;
}

int ConfigSystem::GetHisStorageTime() {
    return tableToml_["history"]["cycle"].value_or(300);//5 min
}

int ConfigSystem::GetHisStorageDays() {
    return tableToml_["history"]["days"].value_or(90);//5 min
}

}
}