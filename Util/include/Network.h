#pragma once

#include <string>
#include <unordered_set>

using namespace std;
namespace Xbat {
namespace Util {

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
};
}
}
