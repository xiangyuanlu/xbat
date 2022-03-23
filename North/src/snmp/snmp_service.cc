#include "snmp_service.h"

#include <sys/types.h>
#include <sys/socket.h>
#include <unistd.h>
#include <netinet/in.h>
#include <spdlog/spdlog.h>
#include "snmp.h"
#include <iostream>
#include <csvparser.h>
#include <cmrc/cmrc.hpp>
#include <GroupManager.h>
#include <G3000Manager.h>

CMRC_DECLARE(csv);
using namespace std;

namespace Xbat {
namespace XNorth {
SnmpService::SnmpService(int port, string snmp_version, string snmp_write, string snmp_read) :
        m_bRunFlag(false),
        m_fdUdpSocket(-1),
        m_pOidMgr(make_shared<OidManager>()) {
    lastNorthTime = std::chrono::steady_clock::now();
    initSnmpArgs(port, snmp_version, snmp_write, snmp_read);
    loadMib();
}

SnmpService::~SnmpService() {
    if (m_fdUdpSocket != -1) {
        close(m_fdUdpSocket);
        m_fdUdpSocket = -1;
    }
}


int SnmpService::Start() {
    if (m_bRunFlag) {
        SPDLOG_ERROR("SnmpService fail m_bRunFlag true");
        return true;
    }
    m_bRunFlag = true;
    if (!startServer()) {
        m_bRunFlag = false;
        SPDLOG_ERROR("SnmpService start server failed");
        return false;
    }
    mq = MetricManager::GetInstance().AddMetricQueue();

    Xbat::GroupManager::GetInstance().UpdateMetric(1);
    Xbat::G3000Manager::GetInstance().UpdateMetric(1);

    thread tm(&SnmpService::CheckAndProcess, this);
    m_threadRun.swap(tm);

    thread tm_time(&SnmpService::EngineTimeRecorder, this);
    m_threadTime.swap(tm_time);

    thread tm_update(&SnmpService::UpdateMetric, this);
    m_threadUpdate.swap(tm_update);
    return true;
}

int SnmpService::Stop() {
    if (!m_bRunFlag) {
        return 0;
    }
    m_bRunFlag = false;
    stopServer();
    m_threadRun.join();
    m_threadTime.join();
    m_threadUpdate.join();
    return 0;
}


std::chrono::time_point<std::chrono::steady_clock> SnmpService::GetLastNorthTime() {
    return lastNorthTime;
}

bool SnmpService::initSnmpArgs(int port, string snmp_version, string snmp_write, string snmp_read) {
    string str;

    m_argSnmp.Port = port;
    m_argSnmp.Community = snmp_read;
    m_argSnmp.Version = 0;
    m_argSnmp.Network = "udp";
    m_argSnmp.Address = "127.0.0.1";
    m_argSnmp.Timeout = 5;
    m_argSnmp.Retries = 3;
    m_argSnmp.MessageMaxSize = 5242880;
    m_argSnmp.UserName = "usm1";
    m_argSnmp.SecurityLevel = 0;
    m_argSnmp.AuthProtocol = "MD5";
    m_argSnmp.AuthPassword = "123456";
    m_argSnmp.PrivProtocol = "DES";
    m_argSnmp.PrivPassword = "1234567812345678";
    m_argSnmp.SecurityEngineId = "80001211";
    m_argSnmp.ContextEngineId = "80001212";
    m_argSnmp.ContextName = "snmp";
    m_argSnmp.authEngineBoots = 1;
    m_argSnmp.authEngineTime = 0;

    char buffer[128] = {0};
    int i;
    int rslt = readlink("/proc/self/exe", buffer, 128);
    if (rslt < 0 || (rslt >= 128)) {
        return false;
    }
    buffer[rslt] = '\0';
    for (i = rslt; i >= 0; i--) {
        if (buffer[i] == '/') {
            buffer[i + 1] = '\0';
            break;
        }
    }
    string fPath = buffer;
    fPath += "Config/snmp.csv";
    if (access(fPath.c_str(), F_OK) != 0) {
        auto fs = cmrc::csv::get_filesystem();
        auto cfgSnmp = fs.open("csv/snmp.csv");
        int fd = open(fPath.c_str(), O_RDWR | O_CREAT, 0660);
        if (fd >= 0) {
            int r = write(fd, cfgSnmp.cbegin(), cfgSnmp.size());
            close(fd);
            system("sync");
        }
    }
    m_sMibFilePath = fPath;

    snmp_init(m_argSnmp);
    return true;
}

bool SnmpService::loadMib() {
    unordered_map<string, unsigned char> tag_map = {
            {"INTEGER32",     TAG_INTEGER},
            {"DisplayString", TAG_OCTET_STRING},
            {"OctetString",   TAG_OCTET_STRING},
    };

    CsvParser *csvparser = CsvParser_new(m_sMibFilePath.c_str(), ",", 1);
    if (csvparser == nullptr) {
        SPDLOG_ERROR("LoadCsv {0} error", m_sMibFilePath.c_str());
        return false;
    }

    const CsvRow *header = CsvParser_getHeader(csvparser);
    if (header == NULL) {
        SPDLOG_ERROR("LoadCsv error:{0}", CsvParser_getErrorMessage(csvparser));
        CsvParser_destroy(csvparser);
        return false;
    }
    CsvParser_getFields(header);

    CsvRow *row;

    m_pOidMgr->Reserve(1200);
    int iCount = 1;
    while ((row = CsvParser_getRow(csvparser))) {
        iCount++;
        const char **rowFields = CsvParser_getFields(row);
        if (rowFields == nullptr) {
            CsvParser_destroy_row(row);
            break;
        }

        auto checkData = [&](const char *c, string &s) {
            if (c == nullptr) {
                return false;
            }
            s = c;
            return true;
        };

        string cell_oid = "";
        string cell_tag = "";
        string resource_id = "";
        string value_type = "";
        string cell_value = "";
        checkData(rowFields[2], cell_oid);
        checkData(rowFields[4], cell_tag);
        checkData(rowFields[1], resource_id);
        checkData(rowFields[3], value_type);
        checkData(rowFields[6], cell_value);

        if (cell_oid == "" || cell_tag == "" || resource_id == "" || value_type == "") {
            SPDLOG_ERROR("snmp load mib: fail({0})", iCount);
            continue;
        }

        if (value_type == "static") {
            if (!m_pOidMgr->AddOidStatic(resource_id, cell_oid,
                                         tag_map.find(cell_tag) == tag_map.end() ? TAG_OCTET_STRING : tag_map[cell_tag],
                                         cell_value)) {
                SPDLOG_INFO("snmp load mib: oid({0}) parse failed", cell_oid.c_str());
            }
        } else {
            //将单节电池进行逐一添加
            if (!m_pOidMgr->AddOid(resource_id, cell_oid,
                                   tag_map.find(cell_tag) == tag_map.end() ? TAG_OCTET_STRING
                                                                                  : tag_map[cell_tag])) {
                SPDLOG_INFO("snmp load mib: oid({0}) parse failed", cell_oid.c_str());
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

void SnmpService::UpdateMetric() {
    while (m_bRunFlag) {
        this_thread::sleep_for(chrono::milliseconds(300));
        auto metrics = mq->GetMetrics();

        for (auto m : metrics) {
            m_pOidMgr->Update(m->ID(), m->ValueTxt());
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
            SPDLOG_ERROR("snmp udp socket error");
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
    std::vector<cbyte> recv_buf;
    std::vector<cbyte> send_buf;
    recv_buf.resize(64 * 1024);
    socklen = sizeof(client_addr);

    rv = recvfrom(m_fdUdpSocket, recv_buf.data(), recv_buf.size(), 0, (struct sockaddr *) &client_addr, &socklen);
    if (rv < 1) {
        SPDLOG_ERROR("snmp recv error");
        return;
    }

    lastNorthTime = std::chrono::steady_clock::now();
    auto recv_msg = ParseMessage(m_argSnmp, recv_buf);
    if (recv_msg == nullptr) {
        SPDLOG_ERROR("snmp parse msg failed(len={0})", rv);
        return;
    }

    int ret = recv_msg->CheckMessage(m_argSnmp);//no use
    if (ret != ERROR_OK && recv_msg->Version() == SNMP_VERSION_3) {
        if (BuildReport(m_argSnmp, recv_msg, ret, send_buf) != ERROR_OK) {
            SPDLOG_ERROR("snmp build report failed");
            return;
        }
    } else {
        //下发控制
        //if (recv_msg->GetPdu().PduType() == TAG_SNMP_SET && m_pControl != nullptr) {
        //  oidControl(recv_msg);
        //}


        if (BuildResponse(m_argSnmp, recv_msg, m_pOidMgr, send_buf) != ERROR_OK) {
            SPDLOG_ERROR("snmp build response failed");
            return;
        }
    }

    rv = sendto(m_fdUdpSocket, send_buf.data(), send_buf.size(), MSG_DONTWAIT, (struct sockaddr *) &client_addr,
                socklen);
    if (rv < send_buf.size()) {
        SPDLOG_ERROR("snmp send to failed:{0}", rv);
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
        SPDLOG_ERROR("snmp create udp socket failed");
        return false;
    }
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = htonl(INADDR_ANY);
    server_addr.sin_port = htons(m_argSnmp.Port);
    if (bind(m_fdUdpSocket, (struct sockaddr *) &server_addr, sizeof(server_addr)) == -1) {
        SPDLOG_ERROR("snmp create udp bind({0}) failed", m_argSnmp.Port);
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

}
}