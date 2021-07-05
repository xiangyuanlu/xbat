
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
            Xbat::Util::Exec::Run(cmd);
            Xbat::Util::Exec::Run("hwclock -uw");
            return true;
        }
    }
    return false;
}

tuple<string, string, int, int> ConfigTime::GetTimeSyncInfo() {
    return {"127.0.0.1", "", 0, 0};//time_server  last_update_time update_status auto_update
}

int ConfigTime::SetTimeSyncConfig(string ip, int status, int autoUpdate) {
    return 0;
}

int ConfigTime::SetTimeSyncUpdate(string time) {
    return 0;
}

}
}
