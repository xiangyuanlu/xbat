#ifndef XWEB_NET_MANAGE
#define XWEB_NET_MANAGE

#include "component.h"
#include "../../common/typedef.h"
#include "../../common/json/CJsonObject.h"
typedef struct NetConfig {
    string m_sInterfaceId;
    string m_sHwaddr;
    string m_sIp;
    string m_sNetmask;
    string m_sGateway;
} S_NetConfig;

class NetManager {
public:
    NetManager();
    ~NetManager();
    NetManager(const NetManager &) = delete;
    NetManager &operator=(const NetManager &) = delete;

    void searchNetConfig();
    S_NetConfig getNetConfigs();
    bool setNetConfig(const NetConfig &netConfig);

    string IpFormat(const string &ip);
    bool IpCheck(string &ip);
private:
    S_NetConfig m_netConfig;

};
#endif