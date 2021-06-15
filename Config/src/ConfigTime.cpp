
#include <ConfigTime.h>
#include <Exec.h>
#include <unistd.h>

namespace Xbat {
namespace Config {

ConfigTime::ConfigTime() {
    PeelFile("ntp.toml");
    PeelFile("timezone.toml");
    fullPath_ = CurrentDir() + "/Config/ntp.toml";
    string timeZonePath = CurrentDir() + "/Config/timezone.toml";
    tableToml_ = toml::parse_file(fullPath_);
    timeZoneToml = toml::parse_file(timeZonePath);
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
    auto arr = timeZoneToml["timezone"].as_array();
    if (arr == nullptr) {
        return 40;
    }
    int iNum = arr->size();
    for (int i = 0; i < iNum; i++) {
        string path = timeZoneToml["timezone"][i]["path"].value_or("");
        if (path == cur_time_zone_path) {
            return timeZoneToml["timezone"][i]["id"].value_or(40);
        }
    }
    return 40;
}

bool ConfigTime::SetTimeZone(int time_zone) {
    if (time_zone <= 0) {
        return true;
    }
    //设置时区
    auto arr = timeZoneToml["timezone"].as_array();
    if (arr == nullptr) {
        return false;
    }
    int iNum = arr->size();
    for (int i = 0; i < iNum; i++) {
        int id = timeZoneToml["timezone"][i]["id"].value_or(0);
        if (id == time_zone) {
            string timezonePath = timeZoneToml["timezone"][i]["path"].value_or("");
            string cmd = "ln -sf " + timezonePath + " /etc/localtime";
            Xbat::Util::Exec::Exec::Run(cmd);
            Xbat::Util::Exec::Exec::Run("hwclock -uw");
            return true;
        }
    }
    return false;
}
}
}
