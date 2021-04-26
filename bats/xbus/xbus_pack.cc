#include "xbus_pack.h"
#include <iomanip>
#include <sstream>

XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int i_param1, int i_param2,
        int recvLen): recvLen_(recvLen), cmd_(cmd){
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


XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int addr, int recvLen): recvLen_(recvLen), cmd_(cmd){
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

XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int addr, int caliPoint,
        float factor, int recvLen, bool isRestore): recvLen_(recvLen), cmd_(cmd) {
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

XBusPack::XBusPack(E_XBUSPROTOCOL cmd, int addr, const char* data,
        int dataLen, int recvLen):recvLen_(recvLen), cmd_(cmd) {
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

bool XBusPack::SendPacketTransform(int tAddr) {
    char* newSend = new char[sendLen_+1];
    int index = 0;
    newSend[index++] = 0xAB;
    newSend[index++] = tAddr;
    newSend[index++] = sendBuf_[1];
    newSend[index++] = sendBuf_[2];
    newSend[index++] = CmdTransform();
    for (int  i = 0;  i < sendLen_ - 6; i++) {
        newSend[index++] = sendBuf_[4 + i];
    }

    auto crc = ComputeCRC((const unsigned char*)newSend, index);
    newSend[index++] = (crc >> 0) & 0xff;
    newSend[index++] = (crc >> 8) & 0xff;
    delete[] sendBuf_;
    sendBuf_ = newSend;
    sendLen_++;

    delete[] recvBuf_;
    recvLen_++;
    recvBuf_ = new char[recvLen_];
    return true;
}

bool XBusPack::RecvPacketTransform() {
    memmove(recvBuf_+1, recvBuf_+2, recvLen_-2);
    return true;
}

char XBusPack::CmdTransform() {
    switch (cmd_) {
        //Measuring and acquiring
        case XBUS_MeasureV:
            return 0x70;
        case XBUS_MeasureR:
            return 0x71;
        case XBUS_MeasureT:
            return 0x72;
        case XBUS_MeasureI:
            return 0x73;
        case XBUS_MeasureRCal:
            return 0x75;
        case XBUS_MeasureVandT:
        case XBUS_MeasureGV:
            return 0;

         //Calibration
        case XBUS_CalV:
        case XBUS_CalR:
        case XBUS_CalT:
        case XBUS_CalI1:
        case XBUS_CalI2:
            return cmd_;
        case XBUS_CalV1:
        case XBUS_CalV2:
            return 0;

        //Address Auto-Setting
        case XBUS_AddrAutoSetting:
            return 0x80;
        case XBUS_AddrManualSetting:
        case XBUS_AddrManualReading:
            return 0;

        //I-Sensor Range Setting
        case XBUS_SettingISensorRange:
            return 0x90;
        case XBUS_SettingVSensorRange:
            return 0;

        //Balance Discharge Setting
        case XBUS_BalanceDischargeSettingStart:
        case XBUS_BalanceDischargeSettingStop:
            return 0;

        //Alarm Setting
        case XBUS_AlarmVHigh:
            return 0xA0;
        case XBUS_AlarmVLow:
            return 0xA1;
        case XBUS_AlarmRPreSettingLevel:
            return 0xA2;
        case XBUS_AlarmTHighLevel:
            return 0xA3;
        case XBUS_AlarmTLowLevel:
            return 0xA4;
        case XBUS_AlarmIHighLevel:
            return 0xA5;
        case XBUS_AlarmClear:
            return cmd_;

        case XBUS_SettingBaudrate://Baudrate Setting
        case XBUS_GetVersion:
            return cmd_;
        case XBUS_UpgradeMode:
            return 0;
        case XBUS_AddrSeting:
            return 0;
        default:
            return 0;
    }
}
