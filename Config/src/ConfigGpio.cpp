#include "ConfigGpio.h"
#include <unistd.h>
#include <thread>

namespace Xbat {

namespace Config {




ConfigGpio::ConfigGpio() {
    if(0 == access("/proc/net/can",F_OK)){
        PeelFile("gpio_v3.toml");
        fullPath_ = CurrentDir() + "/Config/gpio_v3.toml";
    }
    else{
        PeelFile("gpio.toml");
        fullPath_ = CurrentDir() + "/Config/gpio.toml";
    }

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
    //B21版本支持173 GPIO,为了避免升级带来的手动操作,此处进习加固处理
    if(gpios.count("Alarm_173") == 0)
        gpios["Alarm_173"] = make_shared<Util::Gpio>("Alarm_173", "out", 173);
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

int ConfigGpio::Set(std::vector<IoBody> &ios){
    std::lock_guard<std::mutex> lk(mtx);
    int ret = 0;
    for(auto & item:ios) {
        int tmp = OUT(item.name,item.value);
        if (-10 == tmp) {
            ret = tmp;
        }
    }

    std::this_thread::sleep_for(10ms);
    OUT("DO_LE", 1);
    std::this_thread::sleep_for(10ms);
    OUT("DO_LE", 0);
    return ret;
}

}
}