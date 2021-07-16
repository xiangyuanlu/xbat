#pragma once

#include <string>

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
};
}
}
