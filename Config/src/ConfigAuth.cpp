
#include <ConfigAuth.h>
#include <spdlog/spdlog.h>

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

int ConfigAuth::Login(string &usrName, string &password) {
  int ret = -1;
  int buteFlag = tableToml_["auth"]["bruteForce"].value_or(0);

  static int tlast = std::time(0);
  static int tryTimes = 0;

    if (tableToml_["auth"]["account"].value_or("admin") == usrName &&
        tableToml_["auth"]["password"].value_or("admin123") == password) {
        ret = 0;
    }

  if (buteFlag) {
    int tnow = std::time(0);

    if ((tnow - tlast) < 120) {
      if (tryTimes > 4) {
        ret = -2;
      }
    } else {
      tryTimes = 0;
    }

    if (-1 == ret) {
      tryTimes++;
      tlast = tnow;
    }
    if (0 == ret) {
      tryTimes = 0;
    }
  }

  return ret;
}

bool ConfigAuth::LoginCheck(string &psmd5) {
    return true;
}
}
}
