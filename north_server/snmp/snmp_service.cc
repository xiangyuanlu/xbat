//
// Created by zhangyongchang on 2019/11/6.
//

#include "snmp_service.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>

#include "log.h"
#include "excel/excel_reader.h"
#include "lib/snmp.h"
#include <iostream>
#include "../../bats/bat_manager.h"
#include "../../common/file_util.h"

using namespace xbrother;
using namespace std;

SnmpService::SnmpService() :
  m_bRunFlag(false),
  lastNorthTime(0),
  northTimeout(-1),
  m_fdUdpSocket(-1),
  m_pOidMgr(make_shared<OidManager>()) {

}

SnmpService::~SnmpService() {
    if (m_fdUdpSocket != -1) {
        close(m_fdUdpSocket);
        m_fdUdpSocket = -1;
    }
}

string SnmpService::Name() {
      return "snmp";
}

bool SnmpService::Init(const unordered_map<string, string> &params/*, const shared_ptr<IUpdateValue> &set_value_handler*/) {
    //m_pControl = set_value_handler;
    //初始化参数
    if (!initSnmpArgs(params)) {
        Errorf("SnmpService Init fail");
        return false;
    }

    return loadMib();
}

bool SnmpService::Start() {
    if (m_bRunFlag) {
        Errorf("SnmpService fail m_bRunFlag true");
        return true;
    }
    m_bRunFlag = true;
    if (!startServer()) {
        m_bRunFlag = false;
        Errorf("SnmpService start server failed");
        return false;
    }
    thread tm(&SnmpService::CheckAndProcess, this);
    m_threadRun.swap(tm);

    thread tm_time(&SnmpService::EngineTimeRecorder, this);
    m_threadTime.swap(tm_time);

    return true;
}

void SnmpService::Stop() {
    if (!m_bRunFlag) {
        return;
    }
    m_bRunFlag = false;
    stopServer();
    m_threadRun.join();
    m_threadTime.join();
}

bool SnmpService::UpdateValue(const string &resource_id, const string &value) {
    return (m_pOidMgr->Update(resource_id, value) == 0);
}


bool SnmpService::NorthTimeout(){
    if(northTimeout<0){
        return false;
    }
    if(lastNorthTime<=0) return false;
    uint32_t tmNow=std::time(nullptr);
    if(tmNow-lastNorthTime<northTimeout) return false;

    return true;
}

void SnmpService::SetNorthTimeout(int to){
    northTimeout=to;
}

bool SnmpService::initSnmpArgs(const unordered_map<string, string> &params) {
    string str;

    T_Snmp tSnmp;
    BatManager *pBatMng = BatManager::Inst();
    if (pBatMng->GetSnmpConfig(tSnmp)) {
        m_argSnmp.Port = tSnmp.iPort;
        m_argSnmp.Community = tSnmp.sCommunityRead;
    } else {
        m_argSnmp.Port            = atoi(getValue(params, "Port", "161").c_str());
        m_argSnmp.Community       = getValue(params, "Community", "public");
    }

    m_argSnmp.Version         = atoi(getValue(params, "Version", "0").c_str());
    m_argSnmp.Network         = getValue(params, "Network", "udp");
    m_argSnmp.Address         = getValue(params, "Address", "Address").c_str();
    m_argSnmp.Timeout         = atoi(getValue(params, "Timeout", "5").c_str());
    m_argSnmp.Retries         = atoi(getValue(params, "Retries", "3").c_str());
    m_argSnmp.MessageMaxSize  = atoi(getValue(params, "MessageMaxSize", "5242880").c_str());
    m_argSnmp.UserName        = getValue(params, "UserName", "u1");
    m_argSnmp.SecurityLevel   = atoi(getValue(params, "SecurityLevel", "0").c_str());
    m_argSnmp.AuthProtocol    = getValue(params, "AuthProtocol", "MD5");
    m_argSnmp.AuthPassword    = getValue(params, "AuthPassword", "123456");
    m_argSnmp.PrivProtocol    = getValue(params, "PrivProtocol", "DES");
    m_argSnmp.PrivPassword    = getValue(params, "PrivPassword", "1234567812345678");
    m_argSnmp.SecurityEngineId = getValue(params, "SecurityEngineId", "80001211");
    m_argSnmp.ContextEngineId = getValue(params, "ContextEngineId", "80001212");
    m_argSnmp.ContextName     = getValue(params, "ContextName", "snmp");
    m_argSnmp.authEngineBoots = 1;
    m_argSnmp.authEngineTime  = 0;

    string configFile = CurrentDir() + "/config/global/XBM_snmp_mib.xlsx";
    m_sMibFilePath = getValue(params, "MIBFile", configFile);

    snmp_init(m_argSnmp);
    return true;
}

bool SnmpService::loadMib() {
    unordered_map<string, unsigned char> tag_map = {
        {"INTEGER32",     TAG_INTEGER},
        {"DisplayString", TAG_OCTET_STRING},
        {"OctetString",   TAG_OCTET_STRING},
    };
    xbrother::excel::ExcelReader excel_reader;

    if (!excel_reader.open(m_sMibFilePath.data())) {
        Errorf("snmp read mib file(%s) failed", m_sMibFilePath.c_str());
        return false;
    }

    auto static_sheet = excel_reader.getSheet("测点表");
    if (static_sheet == nullptr) {
        Errorf("snmp read mib file(%s) failed:read sheet(测点表) error", m_sMibFilePath.c_str());
        return true;
    }
    int row_count = static_sheet->getDimension().lastRow - 1;
    if (row_count <= 0) {
        Errorf("snmp read mib file(%s) oid empty", m_sMibFilePath.c_str());
        return true;
    }
    m_pOidMgr->Reserve(row_count);

    //添加单节电池状态表
    for (int r = 2; r <= static_sheet->getDimension().lastRow - 1; ++r) {
        const auto cell_oid = static_sheet->getCell(r, 5);
        const auto cell_tag = static_sheet->getCell(r, 7);
        const auto cell_id = static_sheet->getCell(r, 4);
        const auto cell_valueType = static_sheet->getCell(r, 6);
        const auto cell_value = static_sheet->getCell(r, 9);

        if (cell_oid == nullptr || cell_tag == nullptr || cell_id == nullptr || cell_valueType == nullptr) {
            Errorf("snmp load mib: fail(%d)", r);
            continue;
        }
        string oid_string = cell_oid->value;
        if (oid_string.size() == 0) {
            continue;
        }
        string resource_id = cell_id->value;
        string value_type = cell_valueType->value;
        if (value_type == "static") {
            if (cell_value == nullptr) {
                Errorf("snmp load mib: fail(%d)", r);
                continue;
            }
            if (!m_pOidMgr->AddOidStatic(cell_id->value, cell_oid->value, tag_map.find(cell_tag->value) == tag_map.end() ? TAG_OCTET_STRING : tag_map[cell_tag->value], cell_value->value)) {
                Errorf("snmp load mib: oid(%s) parse failed", cell_oid->value.c_str());
            }
        } else {
            //将单节电池进行逐一添加
            if (!m_pOidMgr->AddOid(resource_id, oid_string,
                                   tag_map.find(cell_tag->value) == tag_map.end() ? TAG_OCTET_STRING : tag_map[cell_tag->value])) {
                Errorf("snmp load mib: oid(%s) parse failed", cell_oid->value.c_str());
            }
        }
    }

    m_pOidMgr->Sort();
    return true;
}

void SnmpService::EngineTimeRecorder() {
    while (m_bRunFlag) {
        this_thread::sleep_for(chrono::seconds(3));
        if ((m_argSnmp.authEngineTime + 3) < 0) {
            m_argSnmp.authEngineBoots += 1;
            m_argSnmp.authEngineTime = 0;
        } else {
            m_argSnmp.authEngineTime += 3;
        }
    }
}

void SnmpService::CheckAndProcess() {
    fd_set rfds, wfds;
    struct timeval tv_sleep;
    tv_sleep.tv_sec = 3;
    tv_sleep.tv_usec = 0;
    while (m_bRunFlag) {
        FD_ZERO(&rfds);
        FD_ZERO(&wfds);
        FD_SET(m_fdUdpSocket, &rfds);
        tv_sleep.tv_sec = m_argSnmp.Timeout;
        tv_sleep.tv_usec = 0;
        if (select(m_fdUdpSocket + 1, &rfds, &wfds, nullptr, &tv_sleep) == -1) {
            if (!m_bRunFlag) {
                break;
            }
            Errorf("snmp udp socket error");
            exit(2);
        }
        if (FD_ISSET(m_fdUdpSocket, &rfds)) {
            handleUdpClient();
        }
    }
}

void SnmpService::handleUdpClient() {
    ssize_t rv;
    struct sockaddr_in client_addr;
    socklen_t socklen;
    std::vector<byte> recv_buf;
    std::vector<byte> send_buf;
    recv_buf.resize(64 * 1024);
    socklen = sizeof(client_addr);

    rv = recvfrom(m_fdUdpSocket, recv_buf.data(), recv_buf.size(), 0, (struct sockaddr *) &client_addr, &socklen);
    if (rv < 1) {
        Errorf("snmp recv error");
        return;
    }

    auto recv_msg = ParseMessage(m_argSnmp, recv_buf);
    if (recv_msg == nullptr) {
        Errorf("snmp parse msg failed(len=%d)", rv);
        return;
    }

    int ret = recv_msg->CheckMessage(m_argSnmp);//no use
    if (ret != ERROR_OK && recv_msg->Version() == SNMP_VERSION_3) {
        if (BuildReport(m_argSnmp, recv_msg, ret, send_buf) != ERROR_OK) {
            Errorf("snmp build report failed");
            return;
        }
    } else {
        //下发控制
        //if (recv_msg->GetPdu().PduType() == TAG_SNMP_SET && m_pControl != nullptr) {
        //  oidControl(recv_msg);
        //}


        if (BuildResponse(m_argSnmp, recv_msg, m_pOidMgr, send_buf) != ERROR_OK) {
            Errorf("snmp build response failed");
            return;
        }
    }

    rv = sendto(m_fdUdpSocket, send_buf.data(), send_buf.size(), MSG_DONTWAIT, (struct sockaddr *) &client_addr, socklen);
    if (rv < send_buf.size()) {
        Errorf("snmp send to failed:%d", rv);
    }
}

void SnmpService::oidControl(shared_ptr<IMessage> &recv_msg) {
    string resource_id, str_value;
    int value;
    for (auto var_bind: recv_msg->GetPdu().GetVarBind()) {
        resource_id = m_pOidMgr->GetResourceID(var_bind->oid);
        if (var_bind->value->tag == TAG_INTEGER) {
            if (!get_int_value(*(var_bind->value), &value)) {
                continue;
            }
            str_value = to_string(value);
        } else if (var_bind->value->tag == TAG_OCTET_STRING) {
            if (var_bind->value->len <= 0 || var_bind->value->value == nullptr) {
                continue;
            }
            str_value.assign((const char *) var_bind->value->value, var_bind->value->len);
        } else {
            continue;
        }
        //m_pControl->Update(resource_id, str_value);
    }
}

bool SnmpService::startServer() {
    //初始化socket
    struct sockaddr_in server_addr;
    m_fdUdpSocket = socket(AF_INET, SOCK_DGRAM, 0);
    if (m_fdUdpSocket == -1) {
        Errorf("snmp create udp socket failed");
        return false;
    }
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(m_argSnmp.Port);
    if (bind(m_fdUdpSocket, (struct sockaddr *) &server_addr, sizeof(server_addr)) == -1) {
        Errorf("snmp create udp bind(%d) failed", m_argSnmp.Port);
        return false;
    }

    return true;
}

void SnmpService::stopServer() {
    if (m_fdUdpSocket != -1) {
        close(m_fdUdpSocket);
        m_fdUdpSocket = -1;
    }
}

string SnmpService::getValue(const unordered_map<string, string> &params, const string &key, const string &default_value) {
    if (params.find(key) != params.end()) {
        return params.find(key)->second;
    }
    return default_value;
}
