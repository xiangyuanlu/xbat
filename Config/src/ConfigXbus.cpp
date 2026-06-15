#include <ConfigXbus.h>
#include <spdlog/spdlog.h>
#include <sys/stat.h>
#include <unistd.h>

namespace Xbat {
namespace Config {

namespace {
long GetStatMTimeNsec(const struct stat &statbuf) {
#if defined(__APPLE__)
    return statbuf.st_mtimespec.tv_nsec;
#else
    return statbuf.st_mtim.tv_nsec;
#endif
}
}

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
    struct stat statbuf;
    if (stat(fullPath_.c_str(), &statbuf) == 0) {
        lastModifyTimeSec_ = statbuf.st_mtime;
        lastModifyTimeNsec_ = GetStatMTimeNsec(statbuf);
        lastFileSize_ = statbuf.st_size;
    }
}

ConfigXbus::~ConfigXbus() {}

ConfigXbus &ConfigXbus::GetInstance() {
    static ConfigXbus cfgXbus;
    return cfgXbus;
}

string ConfigXbus::GetDev(int id) {
    ReloadIfChanged();
    std::unique_lock<mutex> lk(mtxFile_);
    return tableToml_["xbus"][id]["dev"].value_or("");
}

string ConfigXbus::GetName(int id) {
    ReloadIfChanged();
    std::unique_lock<mutex> lk(mtxFile_);
    return tableToml_["xbus"][id]["name"].value_or("");
}

int ConfigXbus::GetBaudrate(int id) {
    ReloadIfChanged();
    std::unique_lock<mutex> lk(mtxFile_);
    return tableToml_["xbus"][id]["baudrate"].value_or(4800);
}

int ConfigXbus::GetProtocol(int id) {
    ReloadIfChanged();
    std::unique_lock<mutex> lk(mtxFile_);
    return tableToml_["xbus"][id]["protocol"].value_or(2);
}

int ConfigXbus::GetXbusQueryTimeout() {
    ReloadIfChanged();
    std::unique_lock<mutex> lk(mtxFile_);
    int timeout = tableToml_["xbus_query_timeout"].value_or(1000);
    if (timeout <= 0) {
        return 1000;
    }
    return timeout;
}

tuple<int, int, int> ConfigXbus::GetSensorCount(int id) {
    ReloadIfChanged();
    std::unique_lock<mutex> lk(mtxFile_);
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

void ConfigXbus::ReloadIfChanged() {
    struct stat statbuf;
    if (stat(fullPath_.c_str(), &statbuf) != 0 ||
        (statbuf.st_mtime == lastModifyTimeSec_ &&
         GetStatMTimeNsec(statbuf) == lastModifyTimeNsec_ &&
         statbuf.st_size == lastFileSize_)) {
        return;
    }

    std::unique_lock<mutex> lk(mtxFile_);
    if (stat(fullPath_.c_str(), &statbuf) != 0 ||
        (statbuf.st_mtime == lastModifyTimeSec_ &&
         GetStatMTimeNsec(statbuf) == lastModifyTimeNsec_ &&
         statbuf.st_size == lastFileSize_)) {
        return;
    }

    try {
        tableToml_ = toml::parse_file(fullPath_);
        lastModifyTimeSec_ = statbuf.st_mtime;
        lastModifyTimeNsec_ = GetStatMTimeNsec(statbuf);
        lastFileSize_ = statbuf.st_size;
        fileChanged_ = false;
        SPDLOG_INFO("ConfigXbus reload fullPath:{0}", fullPath_.c_str());
    } catch (const std::exception &e) {
        SPDLOG_ERROR("ConfigXbus reload failed fullPath:{0} error:{1}", fullPath_.c_str(), e.what());
    }
}
}
}
