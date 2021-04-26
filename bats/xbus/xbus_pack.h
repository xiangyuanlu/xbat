#ifndef XBUS_PACK_H
#define XBUS_PACK_H

#include "../common/crc.h"
#include "../bat_define.h"

class XBusPack {
    friend class XBusPort;
    friend class TtyS;
public:
    XBusPack(E_XBUSPROTOCOL cmd, int i_param1, int i_param2, int recvLen);
    XBusPack(E_XBUSPROTOCOL cmd, int addr, int recvLen);
    XBusPack(E_XBUSPROTOCOL cmd, int addr, int caliPoint, float factor, int recvLen, bool isRestore);
    XBusPack(E_XBUSPROTOCOL cmd, int addr, const char* data, int dataLen, int recvLen);
    ~XBusPack();

    string Dump();
    bool SendPacketTransform(int tAddr);//G3000 Transform G2100, tAddr: Address Transformer
    bool RecvPacketTransform();//G2100 Transform G3000
    char CmdTransform();//G3000 Transform G2100
private:
    char *sendBuf_;
    int sendLen_;
    char *recvBuf_;
    int recvLen_;
    E_XBUSPROTOCOL cmd_;
};


#endif //XBUS_PACK_H