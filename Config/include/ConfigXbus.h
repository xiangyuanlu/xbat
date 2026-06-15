#pragma once

#include <Config.h>
#include <ctime>

namespace Xbat {
namespace Config {

class ConfigXbus : public Config {
public:
    static ConfigXbus &GetInstance();

public:
    string GetDev(int id);

    string GetName(int id);

    int GetBaudrate(int id);

    int GetProtocol(int id);

    int GetXbusQueryTimeout();

    tuple<int, int, int> GetSensorCount(int id);

    bool SetSeneorCount(int id, int rNum, int iNUm, int vNum);

    bool SetBaudrate(int id, int baudrate);

    bool SetProtocol(int id, int protocol);

private:
    ConfigXbus();

    ~ConfigXbus();

    void ReloadIfChanged();

    ConfigXbus(const ConfigXbus &) = delete;

    ConfigXbus &operator=(const ConfigXbus &) = delete;

    time_t lastModifyTimeSec_ = 0;
    long lastModifyTimeNsec_ = 0;
    long long lastFileSize_ = 0;
};
}
}
