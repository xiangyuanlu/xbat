//
// Created by zhangyongchang on 2019/11/6.
//

#ifndef XSNMP_NORTH_APP_H
#define XSNMP_NORTH_APP_H

#include <unordered_map>
#include <memory>
#include <thread>
#include <string>

#include "lib/usm.h"

#include "oid_manager.h"

class SnmpService {
  public:
    SnmpService();
    ~SnmpService();

    string Name();
    bool Init(const unordered_map<string, string> &params/*, const shared_ptr<IUpdateValue> &set_value_handler*/);
    bool Start();
    void Stop();
    bool UpdateValue(const string &resource_id, const string &value);
    bool NorthTimeout();
    void SetNorthTimeout(int to);
    void DeleteGroup(int group);
  protected:
    void CheckAndProcess();
    void EngineTimeRecorder();

  private:
    bool initSnmpArgs(const unordered_map<string, string> &params);
    bool loadMib();
    bool startServer();
    void stopServer();
    void handleUdpClient();
    void oidControl(shared_ptr<IMessage> &recv_msg);
    inline string getValue(const unordered_map<string, string> &params, const string &key, const string &default_value);

private:
    uint32_t lastNorthTime;
    int northTimeout;
    bool m_bRunFlag;
    int m_fdUdpSocket;
    shared_ptr<OidManager> m_pOidMgr;
    //shared_ptr<xbrother::IUpdateValue> m_pControl;
    thread m_threadRun;
    thread m_threadTime;
    SNMPArguments m_argSnmp;
    string m_sMibFilePath;


};

#endif //XSNMP_NORTH_APP_H
