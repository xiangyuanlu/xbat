#pragma once

#include <Config.h>

namespace XbatConfig {

class ConfigGlobal : public Config {
public:
    static ConfigGlobal& GetInstance();

    string getWebPort();
    string getWebIP();
    string getUploadPath();
    string getWWWPath();

    string getLogDir();
    int getLogLevel();
    int getLogSize();
    int getLogFileNum();

    string getDumpPath();
    string getSystemModel();
    string getSystemVersion();


private:
    ConfigGlobal();
    ~ConfigGlobal();
    ConfigGlobal(const ConfigGlobal&) = delete;
    ConfigGlobal& operator=(const ConfigGlobal&) = delete;
};

}  // namespace XbatConfig
