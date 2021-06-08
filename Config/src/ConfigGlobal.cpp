#include <ConfigGlobal.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#include <cmrc/cmrc.hpp>
#include <fstream>

CMRC_DECLARE(yaml);
CMRC_DECLARE(misc);
namespace XbatConfig {

ConfigGlobal::ConfigGlobal() {
    PeelFile("global.toml");
    fullPath = CurrentDir() + "/Config/global.toml";
    tableToml= toml::parse_file(fullPath);
}

ConfigGlobal::~ConfigGlobal() {}

ConfigGlobal& ConfigGlobal::GetInstance() {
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
string_view ConfigGlobal::GetLogDir() {
    return tableToml["log"]["path"].value_or("/xbrother/data/log"sv);
}

string_view ConfigGlobal::GetWebPort() {
    return tableToml["web"]["port"].value_or("80"sv);
}

string_view ConfigGlobal::GetWebIP() {
    return tableToml["web"]["ip"].value_or("0.0.0.0"sv);
}

string_view ConfigGlobal::GetWWWPath() {
    auto fullPath = CurrentDir() + "/www";
    return fullPath;
}

string_view ConfigGlobal::GetUploadPath() {
    return tableToml["web"]["upload_path"].value_or("/xbrother/data/upload"sv);
}

string_view ConfigGlobal::GetDumpPath() {
    return tableToml["breakpad"]["dump_path"].value_or("/xbrother/data/dump"sv);
}

string_view ConfigGlobal::GetSystemModel() {
    return tableToml["system"]["model"].value_or("XBM-G3000"sv);
}

string_view ConfigGlobal::GetSystemVersion() {
    return tableToml["system"]["fw_version"].value_or("XBM_GATE_V3100"sv);
}

}  // namespace XbatConfig
