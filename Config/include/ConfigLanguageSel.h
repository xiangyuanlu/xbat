
#pragma once

#include <Config.h>
#include <set>

namespace Xbat {
namespace Config {

class ConfigLanguageSel : public Config {
public:
    static ConfigLanguageSel &GetInstance();

public:
    string GetLanguage();
    bool SetLanguage(const string &l);

private:
    std::set<std::string> lgAll;

    ConfigLanguageSel();

    ~ConfigLanguageSel();

    ConfigLanguageSel(const ConfigLanguageSel &) = delete;

    ConfigLanguageSel &operator=(const ConfigLanguageSel &) = delete;
};
}
}
