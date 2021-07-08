#include <ConfigXbus.h>

namespace Xbat {
namespace Config {

ConfigXbus::ConfigXbus() {
    PeelFile("xbus.toml");
    fullPath_ = CurrentDir() + "/Config/xbus.toml";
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
    tableToml_["xbus"][id]["r_count"].value<int32_t>() = rNum;
    tableToml_["xbus"][id]["i_count"].value<int32_t>() = iNUm;
    tableToml_["xbus"][id]["v_count"].value<int32_t>() = vNum;
    FileChange();
    Save();
    return true;
}

bool ConfigXbus::SetBaudrate(int id, int baudrate) {
    tableToml_["xbus"][id]["baudrate"].value<int32_t>() = baudrate;
    FileChange();
    Save();
    return true;
}

bool ConfigXbus::SetProtocol(int id, int protocol) {
    return true;

}

bool ConfigXbus::SetModelCount(int id, int r_count, int i_count, int v_count) {
    return true;
}

}
}
