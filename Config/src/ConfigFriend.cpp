#include <ConfigFriend.h>
#include <UtilTime.h>
#include <spdlog/spdlog.h>
#include <stdlib.h>
#include <thread>

using namespace Xbat::Util;

namespace Xbat {
namespace Config {

ConfigFriend::ConfigFriend() {
  PeelFile("friend.toml");
  fullPath_ = CurrentDir() + "/Config/friend.toml";
  tableToml_ = toml::parse_file(fullPath_);
}

ConfigFriend::~ConfigFriend() {}

ConfigFriend& ConfigFriend::GetInstance() {
  static ConfigFriend cfg;
  return cfg;
}

std::vector<FriendInfo> ConfigFriend::GetAllFriends(){
  std::vector<FriendInfo> ret;
  auto arr = tableToml_["friend"].as_array();
  if (arr == nullptr) {
      return ret;
  }

  int iNum = arr->size();
  // SPDLOG_ERROR("+++ config friend size:{0}", iNum);

  for (int i = 0; i < iNum; i++) {
    string ip = tableToml_["friend"][i]["ip"].value_or("");
    string na = tableToml_["friend"][i]["name"].value_or("");
    bool on = tableToml_["friend"][i]["online"].value_or(false);
    int ac = tableToml_["friend"][i]["alarm_count"].value_or(0);

    ret.push_back(FriendInfo(ip,na,on, ac));
  }
  return ret;
}

int ConfigFriend::UpdateFriend(const FriendInfo &f){
  toml::array* arr = tableToml_["friend"].as_array();
  if (!arr) {
    toml::array frnd;
    tableToml_.insert_or_assign("friend", std::forward<toml::array>(frnd));  
  }
  arr = tableToml_["friend"].as_array();
  auto pos = arr->begin();
  for (; pos != arr->end(); pos++) {
    auto ftb = (pos->as_table());
    if(nullptr != ftb){
      string tip = (*ftb)["ip"].value_or("");
      if(tip == f.ip){
        ftb->insert_or_assign("name", f.name);
        ftb->insert_or_assign("online", f.online);
        ftb->insert_or_assign("alarm_count", f.alarm_count);
        return 0;
      }
    }
  }

  toml::table tobj;
  tobj.insert_or_assign("ip", f.ip);
  tobj.insert_or_assign("name", f.name);
  tobj.insert_or_assign("online", f.online);
  tobj.insert_or_assign("alarm_count", f.alarm_count);
  tobj.is_inline(true);

  arr->insert(pos, tobj);

  return 1;
}

int ConfigFriend::UpdateFriend(const std::vector<FriendInfo> &f){
  for(auto &item :f){
    UpdateFriend(item);
  }
  return 0;
}

int ConfigFriend::DelFriend(const FriendInfo &f){
  toml::array* arr = tableToml_["friend"].as_array();
  if (!arr) {
    return -1;
  }

  auto pos = arr->begin();
  for (; pos != arr->end(); pos++) {
    auto ftb = *(pos->as_table());
    string tip = ftb["ip"].value_or("");
    if(tip == f.ip){
      arr->erase(pos);
      return 0;
    }
  }
  return -2;
}

int ConfigFriend::UpdateName(const string& n){
  tableToml_.insert_or_assign("name", n);
  return 0;
}
string ConfigFriend::GetName(){
    return tableToml_["name"].value_or("-");
}

toml::table* ConfigFriend::GetTable(const string& ipp) {
  toml::array* arr = tableToml_["friend"].as_array();
  if (!arr) {
    return nullptr;
  }

  for (toml::node& elem : *arr) {
    auto obj = elem.as_table();
    if ((*obj)["ip"].value_or("") == ipp) {
      return obj;
    }
  }
  return nullptr;
}

}  // namespace Config
}  // namespace Xbat