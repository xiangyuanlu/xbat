
#pragma once

#include <Config.h>

namespace Xbat {
namespace Config {

class ConfigTime : public Config {
public:
    static ConfigTime &GetInstance();

public:

    int GetTimeZone();
    bool SetTimeZone(int time_zone);

    tuple<string, string, int, int, int> GetTimeSyncInfo();
    int SetTimeSyncConfig(string ip, int autoUpdate);
    int SetTimeSyncUpdate(string time, int status);
private:
    ConfigTime();

    ~ConfigTime();

    ConfigTime(const ConfigTime &) = delete;

    ConfigTime &operator=(const ConfigTime &) = delete;

};
}
}
