
#include <ConfigFliter.h>
#include <Exec.h>
#include <unistd.h>

namespace Xbat {
namespace Config {

ConfigFliter::ConfigFliter() {
    PeelFile("fliter.toml");
    fullPath_ = CurrentDir() + "/Config/fliter.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigFliter::~ConfigFliter() {}

ConfigFliter &ConfigFliter::GetInstance() {
    static ConfigFliter cfgTime;
    return cfgTime;
}

// min = 0.31, max = 0.51, std = 0.41, factor= 5},
tuple<int, int, int, int, bool> ConfigFliter::GetFliter(int port){

    int min = 0;
    int max = 0;
    int std_v = 0;
    int fac_v = 0;
    bool legal = false;

    auto arr = tableToml_["r_fliter"].as_array();
    if (arr == nullptr) {
        return {min, max, std_v, fac_v, legal};
    }

    int iNum = arr->size();
    for (int i = 0; i < iNum; i++) {
        int port_cfg = tableToml_["r_fliter"][i]["port"].value_or(-1);
        if(port_cfg == port){
            min = tableToml_["r_fliter"][i]["min"].value_or(0);
            max = tableToml_["r_fliter"][i]["max"].value_or(0);
            std_v = tableToml_["r_fliter"][i]["std"].value_or(0);
            fac_v = tableToml_["r_fliter"][i]["factor"].value_or(0);
            if(max > min){
                legal = true;
            }
            break;
        }
    }
    return {min, max, std_v, fac_v, legal};
}

}
}
