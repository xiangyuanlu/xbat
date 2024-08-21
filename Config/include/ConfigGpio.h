#pragma once

#include <Config.h>
#include <Gpio.h>

namespace Xbat {

namespace Config {

struct IoBody{
    string name;
    int value;
};

class ConfigGpio : public Config {
public:
    static ConfigGpio& GetInstance();

public:
    int IN(const string& io);
    int OUT(const string& io, int val);
    int Set(std::vector<IoBody> &ios);

private:
    std::map<string, shared_ptr<Util::Gpio>> gpios;
    std::mutex mtx;

private:
    ConfigGpio();
    ~ConfigGpio();
    ConfigGpio(const ConfigGpio&) = delete;
    ConfigGpio& operator=(const ConfigGpio&) = delete;
};
}  // namespace config
}  // namespace xassets