
#include <ConfigLanguage.h>
#include <spdlog/spdlog.h>
#include <ConfigLanguageSel.h>

namespace Xbat {
namespace Config {

ConfigLanguage::ConfigLanguage() {
    PeelFile("language.toml");
    fullPath_ = CurrentDir() + "/Config/language.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigLanguage::~ConfigLanguage() {}

ConfigLanguage &ConfigLanguage::GetInstance() {
    static ConfigLanguage cfg;
    return cfg;
}


string ConfigLanguage::Get(const string &key){
        string selected = ConfigLanguageSel::GetInstance().GetLanguage();
        return tableToml_[selected][key].value_or(key);
}

//lcd get from web config, or should assign language
string ConfigLanguage::Get(const string &language, const string &key){
        if("lcd" == language){
            return Get(key);
        }else{
            return tableToml_[language][key].value_or(key);
        }
    }
}
}
