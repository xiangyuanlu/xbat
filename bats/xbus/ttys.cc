#include "ttys.h"
#include "../common/crc.h"
#include <iomanip>
#include <sstream>

TtyS::TtyS(int comNum, int iBaudrate) {
    m_iComNum = comNum;
    CJsonObject obj;
    string xbusName = "XBUS" + to_string(comNum);
    if(obj.BindFile("/xbrother/app/xbat/config/global/xbus2ttys.json")){
        string ttyName = "";
        obj.Get(xbusName,ttyName);
        auto index = ttyName.find(":");
        if (index != string::npos) {
            m_sTtyName = ttyName.substr(0, index);
            m_transfAddr = atoi(ttyName.substr(index+1).c_str());
        }
    }else{
        m_sTtyName = "";
    }
    m_timeout = 500;
    m_errCount = 0;
    m_pCom = nullptr;
    if (m_transfAddr > 0 && iBaudrate == 1200) {
        m_iBaudrate = 9600;
    } else {
        m_iBaudrate = iBaudrate;
    }
}

TtyS::~TtyS() {
    Close();
}

int TtyS::GetBaudrate() {
    return m_iBaudrate;
}

void TtyS::SetBaudrate(int baudrate) {
    if (baudrate == m_iBaudrate) {
        return;
    }
    std::lock_guard<std::mutex> guard(m_mutex);
    Close();
    m_iBaudrate = baudrate;
}

bool TtyS::Open() {
    if (m_sTtyName.size() == 0) {
        return false;
    }
    string param = "transfer=ComTransfer;";
    param += "com=" + m_sTtyName + ";";
    param += "baudrate=" + to_string(m_iBaudrate) + ";";
    param += "timeout=" + to_string(m_timeout) + ";";
    param += "addr=13;"; //该字段目前是出于无用处状态，可写为任意值
    param += "parity=None;";
    param += "databits=8;";
    param += "stopbits=1;";
    param += "flow_control=None";
    m_pCom = CreateTransfer(param.c_str());
    if (m_pCom->Connect() < 0) {
        Errorf("%s open fail", m_sTtyName.c_str());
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
    if (m_transfAddr > 0) {
        packet->SendPacketTransform(m_transfAddr);
    }
    char *sendBuf = packet->sendBuf_;
    char *recvBuf = packet->recvBuf_;
    int sendLen = packet->sendLen_;
    int &recvLen = packet->recvLen_;
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (sendBuf == nullptr || sendLen == 0 || recvBuf == nullptr || m_sTtyName.size() == 0 || recvLen <= 0) {
        recvLen = 0;
        return false;
    }

    if (m_pCom == nullptr) {
        if (!Open()) {
            recvLen = 0;
            return false;
        }
    }

    if (timeout != m_timeout) {
        m_timeout = timeout;
        m_pCom->ResetTimeout(timeout);
    }
    m_pCom->Flush();

    int ret = m_pCom->Send(sendBuf, sendLen);
    if (ret < 0) {
        Errorf("XBUS%d %s write fail,ret:%d", m_iComNum+1, m_sTtyName.c_str(), ret);
        Close();
        recvLen = 0;
        return false;
    }
    int length = m_pCom->Recv(recvBuf, recvLen);
    if (length > 0) {
        m_errCount = 0;
        if (length >= recvLen) {
            unsigned short int crcCheck = CheckCRC((unsigned char *) recvBuf, recvLen - 2);
            unsigned short int crcValue = (unsigned short int)(recvBuf[recvLen - 1] << 8 | recvBuf[recvLen - 2]);
            if (crcCheck == crcValue) {
                Warnf("XBUS%d %s", m_iComNum+1, packet->Dump().c_str());
                if (m_transfAddr > 0) {
                    packet->RecvPacketTransform();
                }
                return true;
            } else {
                crcCheck = ComputeCRC((unsigned char *) recvBuf, recvLen - 2);
                if (crcCheck == crcValue) {
                    Warnf("XBUS%d %s", m_iComNum+1, packet->Dump().c_str());
                    if (m_transfAddr > 0) {
                        packet->RecvPacketTransform();
                    }
                    return true;
                }
                Errorf("XBUS%d SendAndRecv crcCheck fail.", m_iComNum+1);
            }
        } else {
            Errorf("XBUS%d SendAndRecv length(%d) < recvLen(%d)", m_iComNum+1, length, recvLen);
        }
    } else {
        m_errCount++;
        if (m_errCount >= 3) {
            m_errCount = 0;
            Errorf("XBUS%d SendAndRecv recv fail close", m_iComNum+1);
            Close();
        }
    }
    recvLen = length;
    Errorf("XBUS%d %s", m_iComNum+1, packet->Dump().c_str());
    return false;
}

bool TtyS::Send(const char* sendBuf, int sendLen, int timeout) {
    if (sendBuf == nullptr || sendLen <= 0 || m_sTtyName.size() == 0) {
        return false;
    }
    if (m_pCom == nullptr) {
        if (!Open()) {
            return false;
        }
    }
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (timeout != m_timeout) {
        m_timeout = timeout;
        m_pCom->ResetTimeout(timeout);
    }
    m_pCom->Flush();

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
        Warnf("XBUS%d %s", m_iComNum+1, str.c_str());
    }
    if (ret < 0) {
        Errorf("%s write fail,ret:%d", m_sTtyName.c_str(), ret);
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
            Warnf("XBUS%d %s", m_iComNum+1, str.c_str());
        }
    };

    int length = m_pCom->Recv(recvBuf, recvLen);
    if (length == recvLen) {
        m_errCount == 0;
        logFun();
        return true;
    }
    recvLen = length;
    if (length > 0) {
        m_errCount == 0;
    } else {
        Errorf("Recv %s recv fail close", m_sTtyName.c_str());
        m_errCount++;
        if (m_errCount >= 3) {
            Close();
            m_errCount = 0;
        }
    }
    logFun();
    return false;
}

