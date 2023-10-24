
#include <ConfigLanguage.h>
#include <set>
#include <spdlog/spdlog.h>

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

string ConfigLanguage::GetLanguage(){
    return tableToml_["language"]["selected"].value_or("zh-CN");
}

bool ConfigLanguage:: SetLanguage(const string &l){
    std::set<std::string> lgA;
    toml::array* lgArr = tableToml_["alternate"].as_array();
    if (!lgArr) {
        return false;
    }

    for (toml::node& elem : *lgArr) {
        std::string lge = elem.as_string()->get();
        lgA.insert(lge);
    }

    if(lgA.count(l) == 0) {
        return false;
    }

    auto info = tableToml_["language"].as_table();
    if (info) {
        SPDLOG_ERROR("aaa find language table");
        info->insert_or_assign("selected", l);
    } else {
        SPDLOG_ERROR("aaa create language table");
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

string ConfigLanguage::Get(const string &language, const string &key){
        return tableToml_[language][key].value_or(key);
    }
}
}
