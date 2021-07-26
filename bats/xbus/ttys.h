#ifndef XBROTHER_TTY_H
#define XBROTHER_TTY_H

#include "../../common/transfer/transfer.h"
#include "xbus_pack.h"
#include <memory>
#include <mutex>
using namespace xbrother::transfer;

class TtyS {
public:
    TtyS(int comNum);
    ~TtyS();
public:
    void UpdateConfig();
    bool Open();
    void Close();
    bool SendAndRecv(std::shared_ptr<XBusPack> packet, int timeout = 1000);
    bool Send(const char* sendBuf, int sendLen, int timeout = 3000);
    bool Recv(char* recvBuf, int& recvLen);
    int GetTransfAddr() { return m_transfAddr; };
    int GetBaudrate() { return m_baudrate; };
    void SetBaudrate(int baudrate = 0);
private:
    mutex m_mutex;
    int m_comNum = -1;
    int m_baudrate;
    int m_transfAddr = -1;
    ITransfer *m_pCom;
    int m_timeout;
    int m_min_timeout;
    int m_sleepTime;
    int m_transfType = 0;
};

#endif //XBROTHER_TTY_H