#pragma once
#include <Config.h>

#include <map>
#include <vector>

namespace Xbat {
namespace Config {

class FriendInfo {
 public:
  FriendInfo(string ipp, string na, bool on):ip(ipp), name(na), online(on){}
  string ip = "";       //电池品牌
  string name = "";       //型号
  bool online = false;     //标称电压
};

class ConfigFriend : public Config {
  public:
    static ConfigFriend& GetInstance();
    std::vector<FriendInfo> GetAllFriends();
    int UpdateFriend(const FriendInfo& f);
    int UpdateFriend(const std::vector<FriendInfo>& f);
    int DelFriend(const FriendInfo& f);
    int UpdateName(const string& n);
    string GetName();

  private:
    ConfigFriend();
    ~ConfigFriend();
    ConfigFriend(const ConfigFriend&) = delete;
    ConfigFriend& operator=(const ConfigFriend&) = delete;

    toml::table* GetTable(const string& ipp);
};
}  // namespace Config
}  // namespace Xbat
