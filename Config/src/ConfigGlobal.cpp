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
    fullPath_ = CurrentDir() + "/Config/global.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigGlobal::~ConfigGlobal() {}

ConfigGlobal &ConfigGlobal::GetInstance() {
    static ConfigGlobal cfgSys;
    return cfgSys;
}

int ConfigGlobal::GetLogLevel() {
    return tableToml_["log"]["level"].value_or(4);
}

int ConfigGlobal::GetLogFileNum() {
    return tableToml_["log"]["file_num"].value_or(10);
}

int ConfigGlobal::GetLogSize() {
    return tableToml_["log"]["file_size"].value_or(1024 * 1024);
}

int ConfigGlobal::GetDebugLogInterval() {
    return tableToml_["log"]["interval"].value_or(30);
}

string ConfigGlobal::GetLogDir() {
    return tableToml_["log"]["path"].value_or("/xbrother/data/log");
}

string ConfigGlobal::GetWebPort() {
    return to_string(tableToml_["web"]["port"].value_or(80));
}

string ConfigGlobal::GetWebIP() {
    return tableToml_["web"]["ip"].value_or("0.0.0.0");
}

string ConfigGlobal::GetWWWPath() {
    auto fullPath = CurrentDir() + "/www";
    return fullPath;
}

string ConfigGlobal::GetUploadPath() {
    return tableToml_["web"]["upload_path"].value_or("/xbrother/data/upload");
}

string ConfigGlobal::GetDumpPath() {
    return tableToml_["breakpad"]["dump_path"].value_or("/xbrother/data/dump");
}

int ConfigGlobal::GetWtdMode() {
    return tableToml_["watchdog"]["mode"].value_or(3);
}

int ConfigGlobal::GetWtdPeriod() {
    return tableToml_["watchdog"]["period"].value_or(10);
}

string ConfigGlobal::GetWtdApp() {
    return tableToml_["watchdog"]["app"].value_or("/xbrother/app/xbat/xbat");
}

int ConfigGlobal::GetWtdMaxFd() {
    return tableToml_["watchdog"]["max_fd"].value_or(240);
}

string ConfigGlobal::GetGroupParamFilePath() {
    string path = tableToml_["soc"]["path"].value_or("");
    if (path == "") {
        path = CurrentDir() + "/GroupParamFile/";
    }
    return path;
}

int ConfigGlobal::GetValuePushMax() {
    return tableToml_["valuePush"]["maxTime"].value_or(300);
}
int ConfigGlobal::GetWebTimeout(){
    return tableToml_["web"]["timeout_sec"].value_or(600);
}

string ConfigGlobal::GetDbsDir() {
    return tableToml_["dbs"]["sqlite"].value_or("/xbrother/data/xtsdb");
}

int ConfigGlobal::GetSafeMod(){
    return tableToml_["web"]["safe_mod"].value_or(0);
}

string ConfigGlobal::GetWebPortEnhance(){
    return to_string(tableToml_["web"]["port_enhance"].value_or(443));
}

}
}
