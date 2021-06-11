#include <ConfigGlobal.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cmrc/cmrc.hpp>
#include <fstream>


namespace Xbat {
namespace Config {

ConfigGlobal::ConfigGlobal() {
    PeelFile("global.toml");
    fullPath = CurrentDir() + "/Config/global.toml";
    tableToml = toml::parse_file(fullPath);
}

ConfigGlobal::~ConfigGlobal() {}

ConfigGlobal &ConfigGlobal::GetInstance() {
    static ConfigGlobal cfgSys;
    return cfgSys;
}

int ConfigGlobal::GetLogLevel() {
    return tableToml["log"]["level"].value_or(4);
}

int ConfigGlobal::GetLogFileNum() {
    return tableToml["log"]["file_num"].value_or(10);
}

int ConfigGlobal::GetLogSize() {
    return tableToml["log"]["file_size"].value_or(1024 * 1024);
}

string ConfigGlobal::GetLogDir() {
    return tableToml["log"]["path"].value_or("/xbrother/data/log");
}

string ConfigGlobal::GetWebPort() {
    return to_string(tableToml["web"]["port"].value_or(80));
}

string ConfigGlobal::GetWebIP() {
    return tableToml["web"]["ip"].value_or("0.0.0.0");
}

string ConfigGlobal::GetWWWPath() {
    auto fullPath = CurrentDir() + "/www";
    return fullPath;
}

string ConfigGlobal::GetUploadPath() {
    return tableToml["web"]["upload_path"].value_or("/xbrother/data/upload");
}

string ConfigGlobal::GetDumpPath() {
    return tableToml["breakpad"]["dump_path"].value_or("/xbrother/data/dump");
}

string ConfigGlobal::GetSystemModel() {
    return tableToml["system"]["model"].value_or("XBM-G3000");
}

string ConfigGlobal::GetSystemVersion() {
    return tableToml["system"]["fw_version"].value_or("XBM_GATE_V3100");
}

}
}
