#include "xbus_pack.h"

/*---------------------------------------XBusPack------------------------------------------*/
string XBusPack::formatAddr(int addr) {
    int l = addr & 0x00ff, h = (addr & 0xff00) >> 8;
    char h_addr[3], l_addr[3];
    ToHexString((unsigned char *)&h, 1, h_addr);
    ToHexString((unsigned char *)&l, 1, l_addr);
    h_addr[2]=0;
    l_addr[2]=0;
    string T_h_addr = h_addr;
    string T_l_addr = l_addr;

    return T_l_addr + T_h_addr; //低字节在前，高字节在后
}

bool XBusPack::pack(string &content) {
    if (content.size() % 2 != 0) {
        return false;
    }
    content = "AB" + content;
    int len = content.size() / 2;
    char *dataHex = new char[len];
    StringToHexIntArray(content, dataHex);
    unsigned short int crc = CheckCRC((unsigned char*)dataHex, len);
    char crcArray[5] = {0};
    ToHexString((unsigned char*)&crc, 2, crcArray);
    content += crcArray;

    delete[] dataHex;
    return true;
}

string XBusPack::PackMeasure(int addr, E_XBUSPROTOCOL cmd) {
    // if (addr <= ADDREST_ZERO || (addr > ADDREST_R_MAX && addr < ADDREST_I_MIN) || addr > ADDREST_I_MAX) {//不允许0x0000
    //     Errorf("MeasurePack addr error");
    //     return "";
    // }
    if (cmd > XBUS_MeasureGV && cmd < XBUS_MeasureV) {
        Errorf("MeasurePack cmd error");
        return "";
    }
    string data = formatAddr(addr) + IntToHexString(cmd);
    pack(data);

    return data;
}

string XBusPack::PackCalibration(int addr, E_XBUSPROTOCOL cmd, int caliPoint, float factor, bool isRestore) {

    string caliPointString;
    string factorString;
    if (!isRestore) {
        char caliPointChar[3] = {0};
        unsigned char *s = (unsigned char *) &caliPoint;
        sprintf(caliPointChar, "%02X", *s);
        caliPointString = caliPointChar;
        memset(caliPointChar, 0, 3);
        sprintf(caliPointChar, "%02X", *(s+1));
        caliPointString += caliPointChar;
        FloatToHex(factor, factorString);
    } else {
        caliPointString = "FFFF";
        factorString = "0000803F"; //Factor: 1.0
    }
    string result = formatAddr(addr) + IntToHexString(cmd) + caliPointString + factorString;
    pack(result);
    return result;
}

string XBusPack::PackAutoAddress(int RAddr, int IAddr) {
    if ((RAddr != ADDREST_ZERO && (RAddr > ADDREST_R_MAX || RAddr < ADDREST_R_MIN))) {
        Errorf("AddressAutoSettingPack RAddr error");
        return "";
    }
    string result = formatAddr(0x0000) + IntToHexString(XBUS_AddrAutoSetting) + formatAddr(RAddr) + formatAddr(IAddr);
    pack(result);

    return result;
}

string XBusPack::PackManualAddress(E_XBUSPROTOCOL cmd,  int currAddr, int IAddr) {
    if (cmd > XBUS_AddrManualReading || cmd < XBUS_AddrManualSetting) {
        Errorf("AddressManualSettingPack cmd error");
        return "";
    }
    string result = formatAddr(currAddr) + IntToHexString(cmd) + formatAddr(0x0000) + formatAddr(IAddr);
    pack(result);

    return result;
}

string XBusPack::PackISensorRange(int addr, int data) {
    if (addr < ADDREST_I_MIN || addr > ADDREST_I_MAX) {//不允许0x0000
        Errorf("ISensorRangeSettingPack addr error");
        return "";
    }
    string iRangeString;
    char iRangeChar[3] = {0};
    unsigned char *s = (unsigned char *) &data;
    sprintf(iRangeChar, "%02X", *s);
    iRangeString = iRangeChar;
    memset(iRangeChar, 0, 3);
    sprintf(iRangeChar, "%02X", *(s+1));
    iRangeString += iRangeChar;

    string cmd = "40";
    string result = formatAddr(addr) + cmd + iRangeString;
    pack(result);

    return result;
}

string XBusPack::PackVSensorRange(int addr, int data) {
    if (addr < ADDREST_V_MIN || addr > ADDREST_V_MAX) {//不允许0x0000
        Errorf("ISensorRangeSettingPack addr error");
        return "";
    }
    string iRangeString;
    char iRangeChar[3] = {0};
    unsigned char *s = (unsigned char *) &data;
    sprintf(iRangeChar, "%02X", *s);
    iRangeString = iRangeChar;
    memset(iRangeChar, 0, 3);
    sprintf(iRangeChar, "%02X", *(s+1));
    iRangeString += iRangeChar;

    string cmd = "44";
    string result = formatAddr(addr) + cmd + iRangeString;
    pack(result);

    return result;
}

string XBusPack::PackAlarmSet(int addr, E_XBUSPROTOCOL cmd) {
    if ((addr > ADDREST_R_MAX && addr < ADDREST_I_MIN) || addr > ADDREST_I_MAX) {//允许0x0000
        Errorf("AlarmSettingPack addr error");
        return "";
    }
    if (cmd > XBUS_AlarmIHighLevel || cmd < XBUS_AlarmVHigh) {
        Errorf("AlarmSettingPack cmd error");
        return "";
    }
    string result = formatAddr(addr) + IntToHexString(cmd);
    pack(result);

    return result;
}

string XBusPack::PackAlarmClear(int addr) {
    if (addr == ADDREST_ZERO || (addr > ADDREST_R_MAX && addr < ADDREST_I_MIN) || addr > ADDREST_I_MAX) {//不允许0x0000
        Errorf("AlarmClearPack addr error");
        return "";
    }
    string cmd = "B0";
    string result = formatAddr(addr) + cmd;
    pack(result);

    return result;
}

string XBusPack::PackBalanceDischargeSet(int addr, E_XBUSPROTOCOL cmd) {
    if (addr == ADDREST_ZERO || addr > ADDREST_R_MAX) {//不允许0x0000
        Errorf("PackBalanceDischargeSet addr error");
        return "";
    }
    if (cmd > XBUS_BalanceDischargeSettingStop || cmd < XBUS_BalanceDischargeSettingStart) {
        Errorf("PackBalanceDischargeSet cmd error");
        return "";
    }
    string result = formatAddr(addr) + IntToHexString(cmd);
    pack(result);

    return result;
}

string XBusPack::PackSettingBaudrate(int addr, int iBaud) {
    string data = formatAddr(addr) + "C3";
    switch (iBaud) {
        case 1200:
            data += "01";
            break;
        case 2400:
            data += "02";
            break;
        case 4800:
            data += "03";
            break;
        case 9600:
            data += "04";
            break;
        default:
            Errorf("PackSettingBaudrate iBaud error,iBaud:%d",iBaud);
            return "";
    }
    pack(data);
    return data;
}

string XBusPack::PackSettingModIndex(int addr, int type) {
    string data = "000035";
    switch (type) {
        case 0:
            data += formatAddr(addr) + "0080";
            break;
        case 1:
            data += "0000" + formatAddr(addr+0x8000);
            break;
        case 2:
            data += "0000" + formatAddr(addr+0x9000);
            break;
        default:
            Errorf("PackSettingModIndex addr error,addr:%d",addr);
            return "";
    }
    pack(data);
    return data;
}


/*---------------------------------------XBusUnpack------------------------------------------*/
bool XBusUnpack::UnpackGetAddrCmd(const string &respStr, string &addr, string &cmd) {
    if (respStr.size() < 10) {
        Errorf("response string size too little:%d", respStr.size());
        return false;
    }
    string head = respStr.substr(0, 2);
    if (head != "AB") {
        Errorf("response head != AB");
        return false;
    }

    string oriCrc = respStr.substr(respStr.size() - 4, 4);
    string content = respStr.substr(0, respStr.size() - 4);
    int len = content.size() / 2;
    char *dataHex = new char[len];
    StringToHexIntArray(content, dataHex);
    unsigned short int crc = CheckCRC((unsigned char *)dataHex, len);
    char crcArray[5] = {0};
    ToHexString((unsigned char *)&crc, 2, crcArray);
    delete[] dataHex;
    string calcCrc = crcArray;
    if (oriCrc != calcCrc) {
        Errorf("oriCrc(%s) != calcCrc(%s)", oriCrc.c_str(), calcCrc.c_str());
        return false;
    }

    addr = respStr.substr(2, 4);
    cmd = respStr.substr(6, 2);

    return true;
}

bool XBusUnpack::UnpackGetData(const string &respStr, int dataOffset, int dataLen, string &data) {
    if (respStr.size() < 12) {
        Errorf("response string size too little: %d", respStr.size());
        return false;
    }

    data = respStr.substr(dataOffset * 2, dataLen * 2);
    return true;
}


