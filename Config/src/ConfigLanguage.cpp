
#include <ConfigLanguage.h>
#include <spdlog/spdlog.h>

namespace Xbat {
namespace Config {

ConfigLanguage::ConfigLanguage() {
    PeelFile("language.toml");
    fullPath_ = CurrentDir() + "/Config/language.toml";
    tableToml_ = toml::parse_file(fullPath_);

    toml::array* lgArr = tableToml_["alternate"].as_array();
    if (lgArr) {
        for (toml::node& elem : *lgArr) {
            std::string lge = elem.as_string()->get();
            lgAll.insert(lge);
        }
    }

}

ConfigLanguage::~ConfigLanguage() {}

ConfigLanguage &ConfigLanguage::GetInstance() {
    static ConfigLanguage cfg;
    return cfg;
}

string ConfigLanguage::GetLanguage(){
    return tableToml_["language"]["selected"].value_or("zh-CN");
}

bool ConfigLanguage::SetLanguage(const string &l){
    if(lgAll.count(l) == 0) {
        SPDLOG_ERROR("language toml alternate do not count cur set:{0}", l);
        return false;
    }
    SPDLOG_TRACE("language set:{0}", l);
    auto info = tableToml_["language"].as_table();
    if (info) {
        SPDLOG_TRACE("language find");
        info->insert_or_assign("selected", l);
    } else {
        SPDLOG_TRACE("language sec not found");
        toml::table tb;
        tb.insert_or_assign("selected", l);
        tableToml_.insert_or_assign("language", tb);
    }
    return true;
}

string ConfigLanguage::Get(const string &key){
        string selected = tableToml_["language"]["selected"].value_or("zh-CN");
        return tableToml_[selected][key].value_or(key);
    }

//lcd get from web config, or should assign language
string ConfigLanguage::Get(const string &language, const string &key){
        if("lcd" == language){
            return Get(key);
        }else{
            string lg = lgAll.count(language) == 0 ? "zh-CN" : language;
            return tableToml_[lg][key].value_or(key);
        }
    }
}
}
