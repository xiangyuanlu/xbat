
#include <ConfigAuth.h>

namespace Xbat {
namespace Config {

ConfigAuth::ConfigAuth() {
    PeelFile("auth.toml");
    fullPath = CurrentDir() + "/Config/auth.toml";
    tableToml = toml::parse_file(fullPath);
}

ConfigAuth::~ConfigAuth() {}

ConfigAuth &ConfigAuth::GetInstance() {
    static ConfigAuth cfgAuth;
    return cfgAuth;
}

bool ConfigAuth::ChangePassword(string &usrName, string &oldPassword,
                                string &newPassword) {
    if (tableToml["auth"]["account"].value_or("admin") == usrName &&
        tableToml["auth"]["password"].value_or("admin123") == oldPassword) {
        tableToml["auth"]["password"].value<string>() = newPassword;
        FileChange();
        Save();
        return true;
    }
    return false;
}

bool ConfigAuth::Login(string &usrName, string &password) {
    if (tableToml["auth"]["account"].value_or("admin") == usrName &&
        tableToml["auth"]["password"].value_or("admin123") == password) {
        return true;
    }
    return false;
}

bool ConfigAuth::LoginCheck(string &psmd5) {
    return true;
}
}
}
