#ifndef XBROTHER_TTY_H
#define XBROTHER_TTY_H

#include "../../common/transfer/transfer.h"
#include "../bat_define.h"
#include "xbus_pack.h"
#include <memory>
#include <mutex>
using namespace xbrother::transfer;

class TtyS {
public:
    TtyS(int comNum, int iBaudrate);
    ~TtyS();
public:
    int GetBaudrate();
    void SetBaudrate(int baudrate);
    bool Open();
    void Close();
    bool SendAndRecv(std::shared_ptr<XBusPack> packet, int timeout = 500);
    bool Send(const char* sendBuf, int sendLen, int timeout = 3000);
    bool Recv(char* recvBuf, int& recvLen);
    int GetTransfAddr() { return m_transfAddr; };
private:
    mutex m_mutex;
    int m_iComNum;
    string m_sTtyName;
    int m_transfAddr = -1;
    int m_iBaudrate;
    ITransfer *m_pCom;
    int m_errCount;
    int m_timeout;
};

#endif //XBROTHER_TTY_H