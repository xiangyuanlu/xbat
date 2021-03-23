#include "xbus_pack.h"
#include <iomanip>
#include <sstream>

XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int i_param1, int i_param2, int recvLen): recvLen_(recvLen){
    recvBuf_ = new char[recvLen];
    switch (cmd) {
        case XBUS_AddrAutoSetting:
        {
            sendBuf_ = new char[10];
            sendLen_ = 10;
            sendBuf_[0] = 0xAB;
            sendBuf_[1] = 0x00;
            sendBuf_[2] = 0x00;
            sendBuf_[3] = cmd;
            sendBuf_[4] = (i_param1 >> 0) & 0xff;
            sendBuf_[5] = (i_param1 >> 8) & 0xff;
            sendBuf_[6] = (i_param2 >> 0) & 0xff;
            sendBuf_[7] = (i_param2 >> 8) & 0xff;
            auto crc = CheckCRC((unsigned char*)sendBuf_, 8);
            sendBuf_[8] = (crc >> 0) & 0xff;
            sendBuf_[9] = (crc >> 8) & 0xff;
            break;
        }
        case XBUS_AddrManualSetting:
        {
            sendBuf_ = new char[10];
            sendLen_ = 10;
            sendBuf_[0] = 0xAB;
            sendBuf_[1] = (i_param1 >> 0) & 0xff;
            sendBuf_[2] = (i_param1 >> 8) & 0xff;
            sendBuf_[3] = cmd;
            sendBuf_[4] = 0x00;
            sendBuf_[5] = 0x00;
            sendBuf_[6] = (i_param2 >> 0) & 0xff;
            sendBuf_[7] = (i_param2 >> 8) & 0xff;
            auto crc = CheckCRC((unsigned char*)sendBuf_, 8);
            sendBuf_[8] = (crc >> 0) & 0xff;
            sendBuf_[9] = (crc >> 8) & 0xff;
            break;
        }
        case XBUS_SettingISensorRange:
        case XBUS_SettingVSensorRange:
        {
            sendBuf_ = new char[8];
            sendLen_ = 8;
            sendBuf_[0] = 0xAB;
            sendBuf_[1] = (i_param1 >> 0) & 0xff;
            sendBuf_[2] = (i_param1 >> 8) & 0xff;
            sendBuf_[3] = cmd;
            sendBuf_[4] = (i_param2 >> 0) & 0xff;
            sendBuf_[5] = (i_param2 >> 8) & 0xff;
            auto crc = CheckCRC((unsigned char*)sendBuf_, 6);
            sendBuf_[6] = (crc >> 0) & 0xff;
            sendBuf_[7] = (crc >> 8) & 0xff;
            break;
        }
        case XBUS_SettingBaudrate:
        {
            sendBuf_ = new char[7];
            sendLen_ = 7;
            sendBuf_[0] = 0xAB;
            sendBuf_[1] = (i_param1 >> 0) & 0xff;
            sendBuf_[2] = (i_param1 >> 8) & 0xff;
            sendBuf_[3] = 0xc3;
            switch (i_param2) {
                case 1200:
                    sendBuf_[4] = 0x01;
                    break;
                case 2400:
                    sendBuf_[4] = 0x02;
                    break;
                case 4800:
                    sendBuf_[4] = 0x03;
                    break;
                case 9600:
                default:
                    sendBuf_[4] = 0x04;
                    break;
            }

            auto crc = CheckCRC((unsigned char*)sendBuf_, 5);
            sendBuf_[5] = (crc >> 0) & 0xff;
            sendBuf_[6] = (crc >> 8) & 0xff;
            break;
        }
        case XBUS_AddrSeting:
        {
            sendBuf_ = new char[10];
            sendLen_ = 10;
            sendBuf_[0] = 0xAB;
            sendBuf_[1] = 0x00;
            sendBuf_[2] = 0x00;
            sendBuf_[3] = 0x35;
            switch (i_param2) {
                case 0:
                    sendBuf_[4] = (i_param1 >> 0) & 0xff;
                    sendBuf_[5] = (i_param1 >> 8) & 0xff;
                    sendBuf_[6] = 0x00;
                    sendBuf_[7] = 0x80;
                    break;
                case 1:
                    i_param1 += 0x8000;
                    sendBuf_[4] = 0x00;
                    sendBuf_[5] = 0x00;
                    sendBuf_[6] = (i_param1 >> 0) & 0xff;
                    sendBuf_[7] = (i_param1 >> 8) & 0xff;
                    break;
                case 2:
                    i_param1 += 0x9000;
                    sendBuf_[4] = 0x00;
                    sendBuf_[5] = 0x00;
                    sendBuf_[6] = (i_param1 >> 0) & 0xff;
                    sendBuf_[7] = (i_param1 >> 8) & 0xff;
                    break;
                default:

                    break;
            }

            auto crc = CheckCRC((unsigned char*)sendBuf_, 8);
            sendBuf_[8] = (crc >> 0) & 0xff;
            sendBuf_[9] = (crc >> 8) & 0xff;
        }
        default:
            return;
    }

    return;
}


XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int addr, int recvLen): recvLen_(recvLen){
    sendBuf_ = new char[6];
    sendLen_ = 6;
    recvBuf_ = new char[recvLen];
    sendBuf_[0] = 0xAB;
    sendBuf_[1] = (addr >> 0) & 0xff;
    sendBuf_[2] = (addr >> 8) & 0xff;
    sendBuf_[3] = cmd;
    auto crc = CheckCRC((unsigned char*)sendBuf_, 4);
    sendBuf_[4] = (crc >> 0) & 0xff;
    sendBuf_[5] = (crc >> 8) & 0xff;
    return;
}

XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int addr, int caliPoint, float factor, int recvLen, bool isRestore): recvLen_(recvLen) {
    sendBuf_ = new char[12];
    sendLen_ = 12;
    recvBuf_ = new char[recvLen];
    sendBuf_[0] = 0xAB;
    sendBuf_[1] = (addr >> 0) & 0xff;
    sendBuf_[2] = (addr >> 8) & 0xff;
    sendBuf_[3] = cmd;
    if (isRestore) {
        sendBuf_[4] = 0xff;
        sendBuf_[5] = 0xff;
        sendBuf_[6] = 0x00;
        sendBuf_[7] = 0x00;
        sendBuf_[8] = 0x80;
        sendBuf_[9] = 0x3f;
    } else {
        unsigned int data = *(unsigned int *)&factor;

        sendBuf_[4] = (caliPoint >> 0) & 0xff;
        sendBuf_[5] = (caliPoint >> 8) & 0xff;
        sendBuf_[6] = data & 0x000000ff;
        sendBuf_[7] = (data & 0x0000ff00)>> 8;
        sendBuf_[8] = (data & 0x00ff0000)>> 16;
        sendBuf_[9] = (data & 0xff000000)>> 24;
    }

    auto crc = CheckCRC((unsigned char*)sendBuf_, 10);
    sendBuf_[10] = (crc >> 0) & 0xff;
    sendBuf_[11] = (crc >> 8) & 0xff;
}

XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int addr, const char* data, int dataLen, int recvLen):recvLen_(recvLen) {
    sendBuf_ = new char[4 + dataLen];
    sendLen_ = 4 + dataLen;
    recvBuf_ = new char[recvLen];
    sendBuf_[0] = addr;
    sendBuf_[1] = cmd;
    for (int i = 0; i < dataLen; i++) {
        sendBuf_[2 + i] = data[i];
    }
    auto crc = ComputeCRC((const unsigned char*)sendBuf_, 2 + dataLen);
    sendBuf_[2 + dataLen] = (crc >> 0) & 0xff;
    sendBuf_[3 + dataLen] = (crc >> 8) & 0xff;
    return;
}

string XBusPack::Dump() {
    string str = "sendData:";
    {
        std::stringstream ss;
        ss << std::setfill('0') << std::hex;
        for (int i = 0; i < sendLen_; i++) {
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)sendBuf_[i]) << " ";
        }
        str += ss.str();
    }
    str += " sendLen:" + to_string(sendLen_) + " recvData:";

    {
        std::stringstream ss;
        ss << std::setfill('0') << std::hex;
        for (int i = 0; i < recvLen_; i++) {
            ss << std::setw(2) << static_cast<unsigned>((unsigned char)recvBuf_[i]) << " ";
        }
        str += ss.str() + " recvLen:" + to_string(recvLen_);
    }
    return str;
}

XBusPack::~XBusPack() {
    if (sendBuf_ != nullptr) {
        delete[] sendBuf_;
    }
    if (recvBuf_ != nullptr) {
        delete[] recvBuf_;
    }
}
