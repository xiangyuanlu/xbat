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

    string GetDbsDir();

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
private:
    ConfigGlobal();

    ~ConfigGlobal();

    ConfigGlobal(const ConfigGlobal &) = delete;

    ConfigGlobal &operator=(const ConfigGlobal &) = delete;
};

}
}
