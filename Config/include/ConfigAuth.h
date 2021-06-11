
#pragma once

#include <Config.h>

namespace Xbat {
namespace Config {

class ConfigAuth : public Config {
public:
    static ConfigAuth &GetInstance();

public:
    bool ChangePassword(string &usrName, string &oldPassword,
                        string &newPassword);

    bool Login(string &usrName, string &password);

    bool LoginCheck(string &psmd5);

private:
    ConfigAuth();

    ~ConfigAuth();

    ConfigAuth(const ConfigAuth &) = delete;

    ConfigAuth &operator=(const ConfigAuth &) = delete;
};
}
}
