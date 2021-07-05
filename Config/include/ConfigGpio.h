#pragma once

#include <Config.h>
#include <Gpio.h>

namespace Xbat {

namespace Config {

class ConfigGpio : public Config {
public:
    static ConfigGpio& GetInstance();

public:
    int IN(const string& io);
    int OUT(const string& io, int val);

private:
    std::map<string, shared_ptr<Util::Gpio>> gpios;

private:
    ConfigGpio();
    ~ConfigGpio();
    ConfigGpio(const ConfigGpio&) = delete;
    ConfigGpio& operator=(const ConfigGpio&) = delete;
};
}  // namespace config
}  // namespace xassets