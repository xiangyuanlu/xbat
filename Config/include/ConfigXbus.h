#pragma once

#include <Config.h>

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

    tuple<int, int, int> GetSensorCount(int id);

    bool SetSeneorCount(int id, int rNum, int iNUm, int vNum);

    bool SetBaudrate(int id, int baudrate);

    bool SetProtocol(int id, int protocol);

    bool SetModelCount(int id, int r_count, int i_count, int v_count);

private:
    ConfigXbus();

    ~ConfigXbus();

    ConfigXbus(const ConfigXbus &) = delete;

    ConfigXbus &operator=(const ConfigXbus &) = delete;
};
}
}
