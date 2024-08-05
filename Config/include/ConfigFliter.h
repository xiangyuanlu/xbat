
#pragma once

#include <Config.h>

namespace Xbat {
namespace Config {

class ConfigFliter : public Config {
public:
    static ConfigFliter &GetInstance();

public:
    tuple<int, int, int, int, bool> GetFliter(int port);
private:
    ConfigFliter();

    ~ConfigFliter();

    ConfigFliter(const ConfigFliter &) = delete;

    ConfigFliter &operator=(const ConfigFliter &) = delete;

};
}
}
