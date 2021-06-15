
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


private:
    ConfigTime();

    ~ConfigTime();

    ConfigTime(const ConfigTime &) = delete;

    ConfigTime &operator=(const ConfigTime &) = delete;

    toml::table timeZoneToml;

};
}
}
