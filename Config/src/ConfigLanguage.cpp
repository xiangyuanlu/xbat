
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
            string lg_sel = language;
            if("en" != lg_sel && "zh-CN" != lg_sel){
                lg_sel = "zh-CN";
            }
            return tableToml_[lg_sel][key].value_or(key);
        }
    }
}
}
