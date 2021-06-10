#include <ConfigXbus.h>

namespace XbatConfig {

ConfigXbus::ConfigXbus() {
    PeelFile("xbus.toml");
    fullPath = CurrentDir() + "/Config/xbus.toml";
    tableToml= toml::parse_file(fullPath);
}

ConfigXbus::~ConfigXbus() {}

ConfigXbus& ConfigXbus::GetInstance() {
    static ConfigXbus cfgXbus;
    return cfgXbus;
}

string ConfigXbus::GetDev(int id) {
    return "";
}

string ConfigXbus::GetName(int id) {
    return "";
}

int ConfigXbus::GetBaudrate(int id) {
    return 9600;
}
int ConfigXbus::GetProtocol(int id) {
    return 2;
}
tuple<int, int, int> ConfigXbus::GetModelCount(int id) {
    return {0, 0, 0};
}

bool ConfigXbus::SetBaudrate(int id, int baudrate) {
    return true;
}
bool ConfigXbus::SetProtocol(int id, int protocol) {
    return true;

}

bool ConfigXbus::SetModelCount(int id, int r_count, int i_count, int v_count) {
    return true;
}

}  // namespace XbatConfig
