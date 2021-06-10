
#pragma once

#include <Config.h>

namespace XbatConfig {

class ConfigAuth : public Config {
public:
    static ConfigAuth& GetInstance();

public:
    bool changePassword(string &usrName, string &oldPassword,
                        string &newPassword);
    bool login(string &usrName, string &password);
    bool loginCheck(string &psmd5);

private:
    ConfigAuth();
    ~ConfigAuth();
    ConfigAuth(const ConfigAuth&) = delete;
    ConfigAuth& operator=(const ConfigAuth&) = delete;
};
}  // namespace XbatConfig
