
#include <ConfigAuth.h>

namespace Xbat {
namespace Config {

ConfigAuth::ConfigAuth() {
    PeelFile("auth.toml");
    fullPath_ = CurrentDir() + "/Config/auth.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigAuth::~ConfigAuth() {}

ConfigAuth &ConfigAuth::GetInstance() {
    static ConfigAuth cfgAuth;
    return cfgAuth;
}

bool ConfigAuth::ChangePassword(string &usrName, string &oldPassword,
                                string &newPassword) {
    if (tableToml_["auth"]["account"].value_or("admin") == usrName &&
        tableToml_["auth"]["password"].value_or("admin123") == oldPassword) {
        auto info = tableToml_["auth"].as_table();
        if (info) {
            info->insert_or_assign("password", newPassword);
            FileChange();
            Save();
        }
        return true;
    }
    return false;
}

bool ConfigAuth::Login(string &usrName, string &password) {
    if (tableToml_["auth"]["account"].value_or("admin") == usrName &&
        tableToml_["auth"]["password"].value_or("admin123") == password) {
        return true;
    }
    return false;
}

bool ConfigAuth::LoginCheck(string &psmd5) {
    return true;
}
}
}
