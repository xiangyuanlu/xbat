#include "ConfigGpio.h"

namespace Xbat {

namespace Config {

ConfigGpio::ConfigGpio() {
    PeelFile("gpio.toml");
    fullPath_ = CurrentDir() + "/Config/gpio.toml";
    tableToml_ = toml::parse_file(fullPath_);

    if (toml::array* arr = tableToml_["gpios"].as_array())
    {
        for (toml::node& elem : *arr)
        {
            string name = (*elem.as_table())["name"].value_or("");
            string dir = (*elem.as_table())["dir"].value_or("");
            int num = (*elem.as_table())["num"].value_or(0);
            if (name.size() > 0 && num > 0 && gpios.count(name) == 0) {
                gpios[name] = make_shared<Util::Gpio>(name, dir, num);
            }
        }
    }
}
ConfigGpio::~ConfigGpio() {}

ConfigGpio& ConfigGpio::GetInstance() {
    static ConfigGpio cfgGpio;
    return cfgGpio;
}

int ConfigGpio::IN(const string& io) {
    if (gpios.count(io) > 0) {
        return gpios[io]->IN();
    }
    return -10;
}
int ConfigGpio::OUT(const string& io, int val) {
    if (gpios.count(io) > 0) {
        return gpios[io]->OUT(val);
    }
    return -10;
}

}
}