#include "ttys.h"
#include "../common/crc.h"

TtyS::TtyS(int comNum, int iBaudrate) {
    m_iComNum = comNum;
    CJsonObject obj;
    string xbusName = "XBUS" + to_string(comNum);
    if(obj.BindFile("/xbrother/app/xbat/config/global/xbus2ttys.json")){
        obj.Get(xbusName,m_sTtyName);
    }else{
        m_sTtyName = "";
    }
    m_timeout = 500;
    m_errCount = 0;
    m_pCom = nullptr;
    m_iBaudrate = iBaudrate;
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

bool TtyS::SendAndRecv(const string &sendMsg, char *recvBuf, int recvLen, int timeout) {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (sendMsg.size() == 0 || m_sTtyName.size() == 0) {
        return false;
    }

    if (m_pCom == nullptr) {
        if (!Open()) {
            return false;
        }
    }

    if (timeout != m_timeout) {
        m_timeout = timeout;
        m_pCom->ResetTimeout(timeout);
    }
    m_pCom->Flush();

    int sendLength = sendMsg.size() / 2;
    memset(m_pMsgSend, 0, 100);
    StringToHexIntArray(sendMsg, m_pMsgSend);

    int ret = m_pCom->Send((const char *)m_pMsgSend, sendLength);
    if (ret < 0) {
        Errorf("%s write fail,ret:%d", m_sTtyName.c_str(), ret);
        Close();
        return false;
    }
    int length = m_pCom->Recv(recvBuf, recvLen);
    if (length > 0) {
        m_errCount = 0;
        if (length >= recvLen) {
            unsigned short int crcCheck = CheckCRC((unsigned char *) recvBuf, recvLen - 2);
            unsigned short int crcValue = (unsigned short int)(recvBuf[recvLen - 1] << 8 | recvBuf[recvLen - 2]);
            if (crcCheck == crcValue) {
                return true;
            } else {
                Errorf("SendAndRecv %s crcCheck fail, crcCheck:%X, crcValue:%X, recvLen:%d", m_sTtyName.c_str(), crcCheck, crcValue, recvLen);
            }
        } else {
            Errorf("SendAndRecv %s length(%d) < recvLen(%d)", m_sTtyName.c_str(), length, recvLen);
        }
    } else {
        m_errCount++;
        if (m_errCount >= 3) {
            m_errCount = 0;
            Errorf("SendAndRecv %s recv fail close", m_sTtyName.c_str());
            Close();
        }
    }
    char outBuf[200] = {0};
    for (int i = 0; i < length; i++) {
        if (i > 100) {
            break;
        }
        sprintf(outBuf + 2 * i, "%02X", recvBuf[i]);
    }
    Errorf("Xbus%d  Send data:%s  Send len:%d  Recv Data:%s  Recv len:%d", m_iComNum+1, (char*)sendMsg.c_str(), ret, outBuf, length);
    return false;
}

bool TtyS::Send(const string &sendMsg, int timeout) {
    if (sendMsg.size() == 0 || m_sTtyName.size() == 0) {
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

    int sendLength = sendMsg.size() / 2;
    memset(m_pMsgSend, 0, 100);
    StringToHexIntArray(sendMsg, m_pMsgSend);

    int ret = m_pCom->Send((const char *)m_pMsgSend, sendLength);
    if (ret < 0) {
        Errorf("%s write fail,ret:%d", m_sTtyName.c_str(), ret);
        Close();
        return false;
    }

    return true;
}

bool TtyS::Recv(string &recvMsg, int recvLen) {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    char recvBuf[COM_RECV_LEN_MAX] = {0};
    char outBuf[COM_RECV_LEN_MAX * 2 + 1] = {0};
    if (m_pCom == nullptr) {
        return false;
    }
    int length = m_pCom->Recv(recvBuf, recvLen);
    if (length > 0) {
        for (int i = 0; i < length; i++) {
            sprintf(outBuf + 2 * i, "%02x", recvBuf[i]);
        }
        m_errCount == 0;
    } else {
        Errorf("Recv %s recv fail close", m_sTtyName.c_str());
        m_errCount++;
        if (m_errCount >= 3) {
            Close();
        }
        return false;
    }
    recvMsg = outBuf;
    recvMsg = ToUpper(recvMsg);

    return true;
}
