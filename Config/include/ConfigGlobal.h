#pragma once

#include <Config.h>

namespace XbatConfig {

class ConfigGlobal : public Config {
public:
    static ConfigGlobal& GetInstance();

    string_view GetWebPort();
    string_view GetWebIP();
    string_view GetUploadPath();
    string_view GetWWWPath();

    string_view GetLogDir();
    int GetLogLevel();
    int GetLogSize();
    int GetLogFileNum();

    string_view GetDumpPath();
    string_view GetSystemModel();
    string_view GetSystemVersion();


private:
    ConfigGlobal();
    ~ConfigGlobal();
    ConfigGlobal(const ConfigGlobal&) = delete;
    ConfigGlobal& operator=(const ConfigGlobal&) = delete;
};

}  // namespace XbatConfig
