#include <ConfigXbus.h>
#include <unistd.h>

namespace Xbat {
namespace Config {

ConfigXbus::ConfigXbus() {
    if(0 == access("/proc/net/can",F_OK)){
        PeelFile("xbus_v3.toml");
        fullPath_ = CurrentDir() + "/Config/xbus_v3.toml";
    }
    else{
        PeelFile("xbus.toml");
        fullPath_ = CurrentDir() + "/Config/xbus.toml";
    }
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigXbus::~ConfigXbus() {}

ConfigXbus &ConfigXbus::GetInstance() {
    static ConfigXbus cfgXbus;
    return cfgXbus;
}

string ConfigXbus::GetDev(int id) {
    return tableToml_["xbus"][id]["dev"].value_or("");
}

string ConfigXbus::GetName(int id) {
    return tableToml_["xbus"][id]["name"].value_or("");
}

int ConfigXbus::GetBaudrate(int id) {
    return tableToml_["xbus"][id]["baudrate"].value_or(4800);
}

int ConfigXbus::GetProtocol(int id) {
    return tableToml_["xbus"][id]["protocol"].value_or(2);
}

tuple<int, int, int> ConfigXbus::GetSensorCount(int id) {
    int r_count = tableToml_["xbus"][id]["r_count"].value_or(0);
    int i_count = tableToml_["xbus"][id]["i_count"].value_or(0);
    int v_count = tableToml_["xbus"][id]["v_count"].value_or(0);
    return {r_count, i_count, v_count};
}

bool ConfigXbus::SetSeneorCount(int id, int rNum, int iNUm, int vNum) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_["xbus"][id].as_table();
    if (info) {
        info->insert_or_assign("r_count", rNum);
        info->insert_or_assign("i_count", iNUm);
        info->insert_or_assign("v_count", vNum);
    }
    return true;
}

bool ConfigXbus::SetBaudrate(int id, int baudrate) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_["xbus"][id].as_table();
    if (info) {
        info->insert_or_assign("baudrate", baudrate);
    }
    return true;
}

bool ConfigXbus::SetProtocol(int id, int protocol) {
    std::unique_lock<mutex> lk(mtxFile_);
    auto info = tableToml_["xbus"][id].as_table();
    if (info) {
        info->insert_or_assign("protocol", protocol);
    }

    return true;

}
}
}
