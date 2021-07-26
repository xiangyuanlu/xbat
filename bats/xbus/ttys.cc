#include "ttys.h"
#include "../common/crc.h"
#include <iomanip>
#include <sstream>
#include "../../config/config/XbusConfig.h"
#include "../../common/json/CJsonObject.h"

TtyS::TtyS(int comNum) {
    m_comNum = comNum;
    m_sleepTime = 0;

    int timeout = 0;
    CJsonObject obj;
    CJsonObject global;
    string configFile = CurrentDir() + "/config/global/config.json";
    if (obj.BindFile(configFile) && obj.Get("global", global)) {
        global.Get("xbus_timeout", timeout);
        global.Get("xbus_sleepTime", m_sleepTime);
    }
    if (m_sleepTime <= 0) {
        m_sleepTime = 100;
    }
    m_min_timeout = timeout > 0 ? timeout : 1000;
    m_timeout = m_min_timeout;
    Errorf("XBUS%d timeout:%d", m_comNum+1, m_timeout);

    m_baudrate = 0;
    m_pCom = nullptr;
    Open();
}

TtyS::~TtyS() {
    Close();
}

void TtyS::SetBaudrate(int baudrate) {
    if (baudrate == m_baudrate) {
        return;
    }
    std::lock_guard<std::mutex> guard(m_mutex);
    m_baudrate = baudrate;
    Close();
}

bool TtyS::Open() {
    if (m_comNum < 0)
        return false;

    XbusConfig *xbus = XbusConfig::Inst();
    string param = "";
    if (xbus->GetType(m_comNum) > 0) {
        param = "transfer=TcpTransfer;";
        param += "ip=" + xbus->GetIp(m_comNum) + ";";
        param += "port=" + to_string(xbus->GetPort(m_comNum)) + ";";
        param += "timeout=500";
        m_transfType = 1;
    } else {
        param = "transfer=ComTransfer;";
        param += "com=" + xbus->GetDevice(m_comNum) + ";";
        if (m_baudrate == 0) {
            m_baudrate = xbus->GetBaudrate(m_comNum);
        }
        param += "baudrate=" + to_string(m_baudrate) + ";";
        param += "timeout=" + to_string(m_timeout) + ";";
        param += "addr=13;"; //该字段目前是出于无用处状态，可写为任意值
        param += "parity=None;";
        param += "databits=8;";
        param += "stopbits=1;";
        param += "flow_control=None";
    }
    m_transfAddr = xbus->GetAddr(m_comNum);
    m_pCom = CreateTransfer(param.c_str());
    if (m_pCom == nullptr) {
        Errorf("Create fail. param error. param:%s ", param.c_str());
    }
    int err = m_pCom->Connect();
    if (err < 0) {
        Errorf("%s open fail, err:%d", param.c_str(), err);
        Close();
        return false;
    }
    m_pCom->Flush();
    return true;
}

void TtyS::Close() {
    if (m_pCom != nullptr) {
        m_pCom->Close();
        Destory(m_pCom);
        m_pCom = nullptr;
    }
}

bool TtyS::SendAndRecv(std::shared_ptr<XBusPack> packet, int timeout) {
    if (packet == nullptr) {
        return false;
    }
    if (m_transfAddr > 0) {
        packet->SendPacketTransform(m_transfAddr);
    }

    char *sendBuf = packet->sendBuf_;
    char *recvBuf = packet->recvBuf_;
    int sendLen = packet->sendLen_;
    int &recvLen = packet->recvLen_;
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (sendBuf == nullptr || sendLen <= 0 || recvBuf == nullptr || recvLen <= 0) {
        recvLen = 0;
        return false;
    }

    if (m_pCom == nullptr) {
        if (!Open()) {
            recvLen = 0;
            return false;
        }
    }

    if (timeout != m_timeout && m_timeout != m_min_timeout) {
        m_timeout = timeout > m_min_timeout ? timeout : m_min_timeout;
        if (m_transfType == 0) {
            m_pCom->ResetTimeout(timeout);
        }
    }
    m_pCom->Flush();
    msleep(m_sleepTime);
    int ret = m_pCom->Send(sendBuf, sendLen);
    if (ret < 0) {
        Errorf("XBUS%d write fail,ret:%d", m_comNum+1, ret);
        Close();
        recvLen = 0;
        return false;
    }

    int length = 0;
    if (m_transfType == 0) {
        length = m_pCom->Recv(recvBuf, recvLen);
    } else {
        int tc = 0;
        while (tc < m_timeout) {
            tc += 500;
            int rc = m_pCom->Recv(recvBuf + length, recvLen - length);
            if (rc > 0) {
                length += rc;
            }
        }
    }
    if (length > 0) {
        if (length >= recvLen) {
            unsigned short int crcValue = 0;
            memcpy((void*)(&crcValue), recvBuf+(recvLen - 2), 2);
            unsigned short int crcCheck = CheckCRC((unsigned char *) recvBuf, recvLen - 2);
            if (crcCheck == crcValue) {
                Warnf("XBUS%d %s", m_comNum+1, packet->Dump().c_str());
                if (m_transfAddr > 0) {
                    packet->RecvPacketTransform();
                }
                return true;
            } else {
                Warnf("crcCheck:%d crcValue:%d", crcCheck, crcValue);
                crcCheck = ComputeCRC((unsigned char *) recvBuf, recvLen - 2);
                if (crcCheck == crcValue) {
                    Warnf("XBUS%d %s", m_comNum+1, packet->Dump().c_str());
                    if (m_transfAddr > 0) {
                        packet->RecvPacketTransform();
                    }
                    return true;
                }
                Errorf("XBUS%d SendAndRecv crcCheck fail.recvLen=%d crcCheck:%d crcValue:%d", m_comNum+1, recvLen, crcCheck, crcValue);
            }
        } else {
            Errorf("XBUS%d SendAndRecv length(%d) < recvLen(%d)", m_comNum+1, length, recvLen);
        }
    }
    recvLen = length;
    Errorf("XBUS%d %s", m_comNum+1, packet->Dump().c_str());
    return false;
}

bool TtyS::Send(const char* sendBuf, int sendLen, int timeout) {
    if (sendBuf == nullptr || sendLen <= 0) {
        return false;
    }
    if (m_pCom == nullptr) {
        if (!Open()) {
            return false;
        }
    }
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (timeout != m_timeout && m_timeout != m_min_timeout) {
        m_timeout = timeout > m_min_timeout ? timeout : m_min_timeout;
        if (m_transfType == 0) {
            m_pCom->ResetTimeout(timeout);
        }
    }
//    m_pCom->Flush();

    int ret = m_pCom->Send(sendBuf, sendLen);
    if (xbrother::log::getLog().getLogLevel() >= 2) {
        string str = "sendData:";
        std::stringstream ss;
        ss << std::setfill('0') << std::hex;
        for (int i = 0; i < sendLen; i++) {
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)sendBuf[i]) << " ";
        }
        str += ss.str();
        str += " sendLen:" + to_string(sendLen);
        Warnf("XBUS%d %s", m_comNum+1, str.c_str());
    }
    if (ret < 0) {
        Errorf("XBUS%d write fail,ret:%d", m_comNum+1, ret);
        Close();
        return false;
    }

    return true;
}

bool TtyS::Recv(char* recvBuf, int& recvLen) {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (recvBuf == nullptr || m_pCom == nullptr) {
        Errorf("Recv error, recvBuf:%d m_pCom:%d", recvBuf, m_pCom);
        recvLen = 0;
        return false;
    }

    auto logFun = [&] () {
        if (xbrother::log::getLog().getLogLevel() >= 2) {
            string str = "recvData:";
            std::stringstream ss;
            ss << std::setfill('0') << std::hex;
            for (int i = 0; i < recvLen; i++) {
                ss << std::setw(2) << static_cast<unsigned>((unsigned char)recvBuf[i]) << " ";
            }
            str += ss.str();
            str += " recvLen:" + to_string(recvLen);
            Warnf("XBUS%d %s", m_comNum+1, str.c_str());
        }
    };

    int length = m_pCom->Recv(recvBuf, recvLen);
    if (length == recvLen) {
        logFun();
        return true;
    }
    recvLen = length;
    if (length <= 0) {
        Errorf("Recv XBUS%d recv fail", m_comNum+1);
    }
    logFun();
    return false;
}

