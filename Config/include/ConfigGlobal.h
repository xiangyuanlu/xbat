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

    string GetSystemModel();

    string GetSystemVersion();


private:
    ConfigGlobal();

    ~ConfigGlobal();

    ConfigGlobal(const ConfigGlobal &) = delete;

    ConfigGlobal &operator=(const ConfigGlobal &) = delete;
};

}
}
