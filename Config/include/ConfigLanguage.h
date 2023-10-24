
#pragma once

#include <Config.h>

namespace Xbat {
namespace Config {

class ConfigLanguage : public Config {
public:
    static ConfigLanguage &GetInstance();

public:
    string GetLanguage();
    bool SetLanguage(const string &l);
    string Get(const string &key);
    string Get(const string &language, const string &key);

private:
    ConfigLanguage();

    ~ConfigLanguage();

    ConfigLanguage(const ConfigLanguage &) = delete;

    ConfigLanguage &operator=(const ConfigLanguage &) = delete;
};
}
}
