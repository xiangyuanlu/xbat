#include <ConfigGlobal.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cmrc/cmrc.hpp>
#include <fstream>


namespace XbatConfig {

ConfigGlobal::ConfigGlobal() {
    peelFile("global.toml");
    fullPath = currentDir() + "/Config/global.toml";
    tableToml= toml::parse_file(fullPath);
}

ConfigGlobal::~ConfigGlobal() {}

ConfigGlobal& ConfigGlobal::GetInstance() {
    static ConfigGlobal cfgSys;
    return cfgSys;
}

int ConfigGlobal::getLogLevel() {
    return tableToml["log"]["level"].value_or(4);
}

int ConfigGlobal::getLogFileNum() {
    return tableToml["log"]["file_num"].value_or(10);
}

int ConfigGlobal::getLogSize() {
    return tableToml["log"]["file_size"].value_or(1024 * 1024);
}
string ConfigGlobal::getLogDir() {
    return tableToml["log"]["path"].value_or("/xbrother/data/log");
}

string ConfigGlobal::getWebPort() {
    return tableToml["web"]["port"].value_or("80");
}

string ConfigGlobal::getWebIP() {
    return tableToml["web"]["ip"].value_or("0.0.0.0");
}

string ConfigGlobal::getWWWPath() {
    auto fullPath = currentDir() + "/www";
    return fullPath;
}

string ConfigGlobal::getUploadPath() {
    return tableToml["web"]["upload_path"].value_or("/xbrother/data/upload");
}

string ConfigGlobal::getDumpPath() {
    return tableToml["breakpad"]["dump_path"].value_or("/xbrother/data/dump");
}

string ConfigGlobal::getSystemModel() {
    return tableToml["system"]["model"].value_or("XBM-G3000");
}

string ConfigGlobal::getSystemVersion() {
    return tableToml["system"]["fw_version"].value_or("XBM_GATE_V3100");
}

}  // namespace XbatConfig
