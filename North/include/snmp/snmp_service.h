#pragma once
#include <unordered_map>
#include <memory>
#include <thread>
#include <string>
#include <North.h>
#include <Monitor/MetricManager.h>

#include "usm.h"

#include "oid_manager.h"

namespace Xbat {
namespace XNorth {

class SnmpService : public North {
public:
    SnmpService(int port, string snmp_version, string snmp_write, string snmp_read);

    ~SnmpService();

    int Start();

    int Stop();

    std::chrono::time_point<std::chrono::steady_clock> GetLastNorthTime();

protected:
    void CheckAndProcess();

    void EngineTimeRecorder();

    void UpdateMetric();

private:
    bool initSnmpArgs(int port, string snmp_version, string snmp_write, string snmp_read);

    bool loadMib();

    bool startServer();

    void stopServer();

    void handleUdpClient();

    void oidControl(shared_ptr<IMessage> &recv_msg);

    inline string getValue(const unordered_map<string, string> &params, const string &key, const string &default_value);

private:
    std::chrono::time_point<std::chrono::steady_clock> lastNorthTime;
    bool m_bRunFlag;
    int m_fdUdpSocket;
    shared_ptr<OidManager> m_pOidMgr;
    //shared_ptr<xbrother::IUpdateValue> m_pControl;
    thread m_threadRun;
    thread m_threadTime;
    thread m_threadUpdate;
    SNMPArguments m_argSnmp;
    string m_sMibFilePath;

    shared_ptr<MetricQueue> mq;

};

}
}