
#include <ConfigLanguageSel.h>
#include <spdlog/spdlog.h>

namespace Xbat {
namespace Config {

ConfigLanguageSel::ConfigLanguageSel() {
    PeelFile("language_sel.toml");
    fullPath_ = CurrentDir() + "/Config/language_sel.toml";
    tableToml_ = toml::parse_file(fullPath_);

    toml::array* lgArr = tableToml_["alternate"].as_array();
    if (lgArr) {
        for (toml::node& elem : *lgArr) {
            std::string lge = elem.as_string()->get();
            lgAll.insert(lge);
        }
    }

}

ConfigLanguageSel::~ConfigLanguageSel() {}

ConfigLanguageSel &ConfigLanguageSel::GetInstance() {
    static ConfigLanguageSel cfg;
    return cfg;
}

string ConfigLanguageSel::GetLanguage(){
    return tableToml_["language"]["selected"].value_or("zh-CN");
}

bool ConfigLanguageSel::SetLanguage(const string &l){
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
}
}