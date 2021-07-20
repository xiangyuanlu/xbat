#include <thread>
#include <unistd.h>
#include <net/if.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <arpa/inet.h>
#include <arpa/nameser.h>
#include <resolv.h>

#include "net_manage.h"
NetManager::NetManager() {

}

NetManager::~NetManager() {

}

S_NetConfig NetManager::getNetConfigs() {
    return m_netConfig;
}

void NetManager::searchNetConfig() {
    m_netConfig.m_sGateway = "";
    m_netConfig.m_sHwaddr = "";
    m_netConfig.m_sInterfaceId = "";
    m_netConfig.m_sIp = "";
    m_netConfig.m_sNetmask = "";

    string result;
    string cmd = "ip route show";
    ExecCmdWithResultOriginal(cmd, result);
    vector<string> vStr;
    vStr = SplitString(result, " ");
    string lastStr = "";
    for (auto &v : vStr) {
        if (lastStr=="via") {
            m_netConfig.m_sGateway = v;
        }
        if (lastStr=="dev") {
            m_netConfig.m_sInterfaceId = v;
        }
        if (lastStr=="src") {
            m_netConfig.m_sIp = v;
        }
        lastStr = v;
    }

    int sockfd;
    struct ifreq ifr;
    unsigned char mac[6];
    if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
        return ;
    }
    strcpy(ifr.ifr_name, m_netConfig.m_sInterfaceId.c_str());
    if (ioctl(sockfd, SIOCGIFHWADDR, &ifr) < 0) {
        close(sockfd);
        return;
    }
    char macCh[20];
    memset(macCh, 0, sizeof(macCh));
    memcpy(mac, ifr.ifr_hwaddr.sa_data, sizeof(mac));
    sprintf(macCh, "%02x:%02x:%02x:%02x:%02x:%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    m_netConfig.m_sHwaddr = macCh;

    strcpy(ifr.ifr_name, m_netConfig.m_sInterfaceId.c_str());
    if (ioctl(sockfd, SIOCGIFNETMASK, &ifr) < 0) {
        close(sockfd);
        return;
    }
    m_netConfig.m_sNetmask = inet_ntoa(((struct sockaddr_in*)&(ifr.ifr_netmask))->sin_addr);
    close(sockfd);
    return ;

}

bool NetManager::setNetConfig(const NetConfig &netConfig) {


    return true;
}

string NetManager::IpFormat(const string &ip) {
    char buf[16] = {0};

    char tempIp[20];
    memset(tempIp, 0, 20);
    memcpy(tempIp, ip.c_str(), ip.size());
    char* next_token = NULL;
    char* ch1 = strtok_r(tempIp, ".", &next_token);
    char* ch2 = strtok_r(nullptr, ".", &next_token);
    char* ch3 = strtok_r(nullptr, ".", &next_token);
    char* ch4 = strtok_r(nullptr, ".", &next_token);
    if (ch1== nullptr || ch2== nullptr || ch3== nullptr || ch4== nullptr) {
        Errorf("IpFormat ch==null");
        return "";
    }
    unsigned int a = stoi(ch1);
    unsigned int b = stoi(ch2);
    unsigned int c = stoi(ch3);
    unsigned int d = stoi(ch4);
    sprintf(buf, "%03d.%03d.%03d.%03d", a, b, c, d);
    return buf;
}

bool NetManager::IpCheck(string &ip) {
    char buf[16] = {0};

    char tempIp[20];
    memset(tempIp, 0, 20);
    memcpy(tempIp, ip.c_str(), ip.size());
    char* next_token = NULL;
    char* ch1 = strtok_r(tempIp, ".", &next_token);
    char* ch2 = strtok_r(nullptr, ".", &next_token);
    char* ch3 = strtok_r(nullptr, ".", &next_token);
    char* ch4 = strtok_r(nullptr, ".", &next_token);
    if (ch1== nullptr || ch2== nullptr || ch3== nullptr || ch4== nullptr) {
        Errorf("IpCheck ch==null");
        return false;
    }
    unsigned int a = stoi(ch1);
    unsigned int b = stoi(ch2);
    unsigned int c = stoi(ch3);
    unsigned int d = stoi(ch4);
    if (a > 255 || b > 255 || c > 255 || d > 255 ) {
        return false;
    }
    sprintf(buf, "%d.%d.%d.%d", a, b, c, d);
    ip = buf;
    return true;
}

