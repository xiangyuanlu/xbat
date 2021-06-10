
#include <ConfigAuth.h>

namespace XbatConfig {

ConfigAuth::ConfigAuth() {
    peelFile("auth.toml");
    fullPath = currentDir() + "/Config/auth.toml";
    tableToml= toml::parse_file(fullPath);
}
ConfigAuth::~ConfigAuth() {}

ConfigAuth& ConfigAuth::GetInstance() {
    static ConfigAuth cfgAuth;
    return cfgAuth;
}

bool ConfigAuth::changePassword(string &usrName, string &oldPassword,
                                string &newPassword) {
    if (tableToml["auth"]["account"].value_or("admin") == usrName &&
        tableToml["auth"]["password"].value_or("admin123") == oldPassword) {
        tableToml["auth"]["password"].value<string>() = newPassword;
        fileChange();
        save();
        return true;
    }
    return false;
}

bool ConfigAuth::login(string &usrName, string &password) {
    if (tableToml["auth"]["account"].value_or("admin") == usrName &&
        tableToml["auth"]["password"].value_or("admin123") == password) {
        return true;
    }
    return false;
}

bool ConfigAuth::loginCheck(string &psmd5) {
    return true;
}
}  // namespace XbatConfig
