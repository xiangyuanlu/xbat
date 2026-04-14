#pragma once

#include <Config.h>

namespace Xbat {
namespace Config {

class ConfigGlobal : public Config {
public:
    static ConfigGlobal &GetInstance();

    string GetWebPort();

    string GetWebIP();

    string GetUploadPath();

    string GetWWWPath();

    string GetLogDir();

    int GetLogLevel();

    int GetLogSize();

    int GetLogFileNum();

    string GetDumpPath();

    int GetWtdMode();

    int GetWtdPeriod();

    string GetWtdApp();

    int GetWtdMaxFd();

    string GetGroupParamFilePath();

    int GetValuePushMax();
    int GetWebTimeout();
    string GetDbsDir();
    int GetSafeMod();
    string GetWebPortEnhance();

    int GetDebugLogInterval();

private:
    ConfigGlobal();

    ~ConfigGlobal();

    ConfigGlobal(const ConfigGlobal &) = delete;

    ConfigGlobal &operator=(const ConfigGlobal &) = delete;
};

}
}
