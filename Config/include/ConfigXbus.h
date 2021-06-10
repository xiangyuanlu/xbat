#pragma once

#include <Config.h>

namespace XbatConfig {

class ConfigXbus : public Config {
public:
    static ConfigXbus& GetInstance();

public:
    string getDev(int id);
    string getName(int id);
    int getBaudrate(int id);
    int getProtocol(int id);
    tuple<int, int, int> getModelCount(int id);

    bool setBaudrate(int id, int baudrate);
    bool setProtocol(int id, int protocol);
    bool setModelCount(int id, int r_count, int i_count, int v_count);

private:
    ConfigXbus();
    ~ConfigXbus();
    ConfigXbus(const ConfigXbus&) = delete;
    ConfigXbus& operator=(const ConfigXbus&) = delete;
};
}  // namespace XbatConfig
