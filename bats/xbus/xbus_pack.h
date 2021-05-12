#ifndef XBUS_PACK_H
#define XBUS_PACK_H

#include "../bat_define.h"

class XBusPack {
    friend class XBusPort;
    friend class TtyS;
public:
    XBusPack(int cmd, int i_param1, int i_param2, int recvLen);
    XBusPack(int cmd, int addr, int recvLen);
    XBusPack(int cmd, int addr, int caliPoint, float factor, int recvLen, bool isRestore);
    XBusPack(int cmd, int addr, const char* data, int dataLen, int recvLen);
    ~XBusPack();

    string Dump();
    bool SendPacketTransform(int tAddr);//G3000 Transform G2100, tAddr: Address Transformer
    bool RecvPacketTransform();//G2100 Transform G3000
    char CmdTransform();//G3000 Transform G2100
//private:
    char sendBuf_[32] = {0};// = nullptr;
    int sendLen_ = 0;
    char recvBuf_[32] = {0};// = nullptr;
    int recvLen_ = 0;
    int cmd_ = 0;
};


#endif //XBUS_PACK_H