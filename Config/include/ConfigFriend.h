#pragma once
#include <Config.h>

#include <map>
#include <vector>
#include <list>

namespace Xbat {
namespace Config {

class FriendInfo {
 public:
  FriendInfo(string ipp, int pact, string na, bool on, int a):ip(ipp), act(pact), name(na), online(on), alarm_count(a){}
  string ip = "";       //电池品牌
  string name = "";       //型号
  bool online = false;     //标称电压
  int alarm_count = 0;
  int act = 1;        //-1:del    1:add
  bool operator < (const FriendInfo& other) const {
    return ip < other.ip;
  }
};

class ConfigFriend : public Config {
  public:
    static ConfigFriend& GetInstance();
    std::vector<FriendInfo> GetAllFriends();
    int UpdateFriend(const FriendInfo& f);
    int UpdateFriend(const std::vector<FriendInfo>& f);
    int RefreshFriend(const std::list<FriendInfo>& f);
    int DelFriend(const FriendInfo& f);
    int UpdateName(const string& n);
    int ClearFriend();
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
