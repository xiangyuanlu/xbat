#pragma once

#include <string>
#include <unordered_set>
#include <vector>

using namespace std;
namespace Xbat {
namespace Util {

class RouteInfo {
 public:
  RouteInfo(string dt, string mk, string gw, string inf,int act):dest(dt), mask(mk), gway(gw), intf(inf), action(act){}
  string dest = "";
  string mask = "";
  string gway = "";
  string intf = "";
  int action = 0;

  bool operator == (const RouteInfo& rinfo) const;
  bool HasZero ();
};

class Network {
public:
    static tuple<string, string, string, string> GetNetWork();

    static bool SetNetwork(const string &ip, const string &mask, const string &gateway);

    static void ResetNetWork();

    static string IpFormat(const string &ip);

    static bool CheckIp(string &ip);

  static void CheckFile(const string &network_name);
  static tuple<string, string, string, string> GetNetWorkByName1(
      const string &network_name);

  static string GetIpByName(const string &network_name);
  static string GetIpByNameRC(const string &network_name);

  static string GetMaskByName(const string &network_name);
  static string GetGatewayName(const string &network_name);
  static string GetMacByName(const string &network_name);
  static int GetStatusByName(const string &network_name);
  static tuple<string, string, string, string> GetNetWorkByName(
      const string &network_name);
  static bool SetNetwork(const string &name, const string &ip,
                         const string &mask, const string &gateway, int status);
  static int GetBondStatus();
  static bool SetBondStatus(int status);
  static bool CheckIpLocal(const string &ip);

  static std::string ExecCmd(const string &cmd);
  static std::vector<RouteInfo> GetRoutes();
  static std::string UpdateRoutes(const std::vector<RouteInfo> r_vec);
  static std::string ExecCmdReturn1stLineOfOutput(const string &cmd);
  static void SaveRoutesCfg();
};
}
}
