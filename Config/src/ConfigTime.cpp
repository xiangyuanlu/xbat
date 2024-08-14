
#include <ConfigTime.h>
#include <Exec.h>
#include <unistd.h>

namespace Xbat {
namespace Config {

ConfigTime::ConfigTime() {
    PeelFile("time.toml");
    fullPath_ = CurrentDir() + "/Config/time.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigTime::~ConfigTime() {}

ConfigTime &ConfigTime::GetInstance() {
    static ConfigTime cfgTime;
    return cfgTime;
}

int ConfigTime::GetTimeZone() {
    string result;
    if (access("/etc/localtime", F_OK) != 0) {
        return 40;
    }
    string cur_time_zone_path = "";
    result = Xbat::Util::Exec::Run("ls -l /etc/localtime");
    auto pos = result.rfind(" ");
    if (pos != string::npos) {
        cur_time_zone_path = result.substr(pos + 1);
    }
    auto arr = tableToml_["timezone"].as_array();
    if (arr == nullptr) {
        return 40;
    }
    int iNum = arr->size();
    for (int i = 0; i < iNum; i++) {
        string path = tableToml_["timezone"][i]["path"].value_or("");
        if (path == cur_time_zone_path) {
            return tableToml_["timezone"][i]["id"].value_or(40);
        }
    }
    return 40;
}

bool ConfigTime::SetTimeZone(int time_zone) {
    if (time_zone <= 0) {
        return true;
    }
    //设置时区
    auto arr = tableToml_["timezone"].as_array();
    if (arr == nullptr) {
        return false;
    }
    int iNum = arr->size();
    for (int i = 0; i < iNum; i++) {
        int id = tableToml_["timezone"][i]["id"].value_or(0);
        if (id == time_zone) {
            string timezonePath = tableToml_["timezone"][i]["path"].value_or("");
            string cmd = "ln -sf " + timezonePath + " /etc/localtime";
            if(0 == access("/proc/net/can",F_OK)){
                    cmd = "sudo " + cmd;
            }
            system(cmd.c_str());
            string hwcmd = "hwclock -uw";
            if(0 == access("/proc/net/can",F_OK)){
                    hwcmd = "sudo " + hwcmd;
            }
            system(hwcmd.c_str());
            return true;
        }
    }
    return false;
}

tuple<string, string, int, int, int> ConfigTime::GetTimeSyncInfo() {
    string time_server = tableToml_["ntpInfo"]["time_server"].value_or("");
    string last_update_time = tableToml_["ntpInfo"]["last_update_time"].value_or("");
    int update_status = tableToml_["ntpInfo"]["update_status"].value_or(0);
    int auto_update = tableToml_["ntpInfo"]["auto_update"].value_or(0);
    int sync_time = tableToml_["ntpInfo"]["sync_time"].value_or(900);
    return {time_server, last_update_time, update_status, auto_update, sync_time};
}

int ConfigTime::SetTimeSyncConfig(string ip, int autoUpdate) {
    auto info = tableToml_["ntpInfo"].as_table();
    if (info) {
        info->insert_or_assign("time_server", ip);
        info->insert_or_assign("auto_update", autoUpdate);
        FileChange();
        Save();
    }
    return 0;
}

int ConfigTime::SetTimeSyncUpdate(string time, int status) {
    auto info = tableToml_["ntpInfo"].as_table();
    if (info) {
        info->insert_or_assign("last_update_time", time);
        info->insert_or_assign("update_status", status);
        FileChange();
        Save();
    }
    return 0;
}

}
}
