#include <ConfigSystem.h>
#include <UtilTime.h>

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
    tableToml_["G3000"]["temp_max"].value<float>() = t_max;
    tableToml_["G3000"]["temp_min"].value<float>() = t_min;
    return 0;
}

int ConfigSystem::GetRelayConfig() {
    return tableToml_["G3000"]["relay"].value_or(0);
}

int ConfigSystem::SetRelayConfig(int relay) {
    tableToml_["G3000"]["relay"].value<int>() = relay;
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
        return -1;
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
    for (wIp; wIp != arr->end(); wIp++) {
        string s_ip = (*(wIp->as_table()))["start_ip"].value_or("");
        string e_ip = (*(wIp->as_table()))["end_ip"].value_or("");
        if (s_ip == old_sIp && e_ip == old_eIp) {
            (*(wIp->as_table()))["start_ip"].value<string>() = new_sIp;
            (*(wIp->as_table()))["end_ip"].value<string>() = new_eIp;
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
    for (wIp; wIp != arr->end(); wIp++) {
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

int ConfigSystem::CheckHostIp(string ip) {
    return 0;
}

int ConfigSystem::GetAlarmTime() {
    return tableToml_["alarm"]["time"].value_or(30);
}

int ConfigSystem::SetAlarmTime(int time) {
    tableToml_["alarm"]["time"].value<int>() = time;
    FileChange();
    Save();
    return 0;
}


}
}