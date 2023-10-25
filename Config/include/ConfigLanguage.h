
#pragma once

#include <Config.h>
#include <set>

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
    std::set<std::string> lgAll;

    ConfigLanguage();

    ~ConfigLanguage();

    ConfigLanguage(const ConfigLanguage &) = delete;

    ConfigLanguage &operator=(const ConfigLanguage &) = delete;
};
}
}
