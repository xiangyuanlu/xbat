#include "xbus_port.h"
#include "../bat_manager.h"
#ifndef XBAT_X86
#include "../bats/FirmwareManager.h"
#endif
#include "xbus_pack.h"
#include <sys/time.h>
#include "../../config/config/XbusConfig.h"

XBusPort *XBusPort::m_pInst[XBUS_MAX_COM_NUM] = {nullptr};

XBusPort::XBusPort(int port_index) : TtyS(port_index), Gpio(port_index) {
    m_iPortIndex = port_index;
    m_iRCnt = 0;
    m_iICnt = 0;
    m_iVCnt = 0;
    m_R_ErrorCount = 0;
    m_TimeCount = 0;
    m_ModeVersion = XbusConfig::Inst()->GetVersion(port_index);//TODO -------------------------
    m_ePortAddrStatus = PORT_ADDRESS_NONE;
    m_ePortStatus = PORT_FREE;
    m_db = XBatDb::Inst(DB_CONFIG);

    m_pTablePortRInfo = dynamic_cast<TablePortRInfo *>(m_db->GetTable(TABLE_PortRInfo));
    m_pTablePortIInfo = dynamic_cast<TablePortIInfo *>(m_db->GetTable(TABLE_PortIInfo));
    m_pTableAlarmHistory = dynamic_cast<TableAlarmHistory *>(XBatDb::Inst(DB_DATA)->GetTable(TABLE_AlarmHistory));

    readFromTable();
}

void XBusPort::readFromTable() {
    std::vector <T_RInfo> vctRInfo;
    std::vector <T_IInfo> vctIInfo;
    std::vector <T_IInfo> vctVInfo;

    m_pTablePortRInfo->GetListByPort(m_iPortIndex, vctRInfo);
    m_pTablePortIInfo->GetListByPort(m_iPortIndex, vctIInfo);
    m_pTablePortIInfo->GetListByPort(m_iPortIndex+10, vctVInfo);
    m_iRCnt = vctRInfo.size();
    m_iICnt = vctIInfo.size();
    m_iVCnt = vctVInfo.size();
    if (m_iICnt > 0 || m_iRCnt > 0) {
        m_ePortAddrStatus = PORT_ADDRESSED;
    }
}

void XBusPort::GetRICnt(int &R_cnt, int &I_cnt, int &V_cnt) {
    R_cnt = m_iRCnt;
    I_cnt = m_iICnt;
    V_cnt = m_iVCnt;
}

bool XBusPort::GetRInfoList(std::vector <T_RInfo> &vctRInfo) {
    return m_pTablePortRInfo->GetListByPort(m_iPortIndex, vctRInfo);
}

bool XBusPort::GetRInfoListByGroup(int group_index, std::vector <T_RInfo> &vctRInfo) {
    return m_pTablePortRInfo->GetListByPortAndGroup(m_iPortIndex, group_index, vctRInfo);
}

bool XBusPort::SetRInfoList(int group_index, int R_start, int R_size, int status) {
    return m_pTablePortRInfo->UpdateList(m_iPortIndex, R_start, R_size, group_index, status);
}

bool XBusPort::ResetRInfoListByGroup(int group_index) {
    return m_pTablePortRInfo->ResetByPortAndGroup(m_iPortIndex, group_index);
}

bool XBusPort::GetIInfoList(std::vector <T_IInfo> &vctIInfo) {
    return m_pTablePortIInfo->GetListByPort(m_iPortIndex, vctIInfo);
}

bool XBusPort::GetVInfoList(std::vector <T_IInfo> &vctIInfo) {
    return m_pTablePortIInfo->GetListByPort(m_iPortIndex + 10, vctIInfo);
}

bool XBusPort::GetIInfoListByGroup(int group_index, std::vector <T_IInfo> &vctIInfo) {
    return m_pTablePortIInfo->GetListByPortAndGroup(m_iPortIndex, group_index, vctIInfo);
}

bool XBusPort::SetIStatus(int I_index, int group, int status) {
    return m_pTablePortIInfo->UpdateList(m_iPortIndex, I_index, group, status);
}

E_PORT_ADDRESS_STATUS XBusPort::GetAddressStatus() {
    return m_ePortAddrStatus;
}

E_PORT_STATUS XBusPort::GetPortStatus() {
    return m_ePortStatus;
}

void XBusPort::initSensorStatus() {
    m_pTablePortRInfo->AddList(m_iPortIndex, m_iRCnt);
    m_pTablePortIInfo->AddList(m_iPortIndex, m_iICnt);
    m_pTablePortIInfo->AddList(m_iPortIndex + 10, m_iVCnt); //>=10 为组电压采集模块
}

bool XBusPort::AutoAddressing() {
    int startTime = GetSystemTimeCount();
    int R_addr = 0x0000, I_addr = 0x8000;
    int V_addr = 0x9001;
    E_GPIO_STATUS gpio_in_status = GPIO_HIGH;

    if (m_ePortStatus != PORT_FREE) {
        return false;
    }
    m_ePortStatus = PORT_BUSY;
    m_ePortAddrStatus = PORT_ADDRESSING;
    BatManager::Inst()->SetStatus(BAT_AUTO_ADDRESS);

    if (GetTransfAddr() > 0) {//该端口连接的是G2100
        //如果当前内阻模块为0，优先执行从G2100读取编址结果，而不必直接发起自动编址
        if (m_iRCnt == 0) {
            auto packet = make_shared<XBusPack>(0x81, R_addr, I_addr, RESP_LEN_10B);
            if (SendAndRecv(packet)) {
                m_iRCnt = *(unsigned short int *) (packet->recvBuf_ + 4);
                m_iICnt = *(unsigned short int *) (packet->recvBuf_ + 6) & 0xff;
            }

            if (m_iRCnt > 0 || m_iICnt > 0) {
                m_ePortAddrStatus = PORT_ADDRESSED;
                initSensorStatus();
                BatManager::Inst()->SetStatus(BAT_IDLE);
                m_ePortStatus = PORT_FREE;
                return true;
            }
        }

        m_iRCnt = 0;
        m_iICnt = 0;
        m_iVCnt = 0;
        auto packet = make_shared<XBusPack>(XBUS_AddrAutoSetting, R_addr, I_addr, RESP_LEN_10B);
        packet->SendPacketTransform(GetTransfAddr());
        Send(packet->sendBuf_, packet->sendLen_, 120000);
        if (!Recv(packet->recvBuf_, packet->recvLen_)) {
            m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
            Errorf("AutoAddressing recv data error");
        }
        packet->RecvPacketTransform();
        if (m_ePortAddrStatus != PORT_ADDRESSED_FAIL) {
            m_iRCnt = *(unsigned short int *) (packet->recvBuf_ + 4);
            m_iICnt = *(unsigned short int *) (packet->recvBuf_ + 6) & 0xff;
        }

        if (m_iICnt > 0 || m_iRCnt > 0) {
            m_ePortAddrStatus = PORT_ADDRESSED;
            ClearAlarm();//编址完成后清除所有模块告警灯
        } else {
            m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
        }
        initSensorStatus();
        BatManager::Inst()->SetStatus(BAT_IDLE);
        m_ePortStatus = PORT_FREE;
        return true;
    }

    m_iRCnt = 0;
    m_iICnt = 0;
    m_iVCnt = 0;
    Gpio::WriteGpio(GPIO_LOW);
    bool first = true;
    Errorf("AutoAddressing start.");
    while (true) {
        gpio_in_status = Gpio::ReadGpio();
        if (gpio_in_status == GPIO_LOW) {
            m_ePortAddrStatus = PORT_ADDRESSED_OK;
            int iCnt = 3;
            while (iCnt > 0)
            {
                iCnt--;
                gpio_in_status = Gpio::ReadGpio();
                if (gpio_in_status == GPIO_HIGH) {
                    break;
                }
                msleep(1000);
            }
            Errorf("gpio in is low, auto address finish");
            break;
        }

        auto addrAuto = make_shared<XBusPack>(XBUS_AddrAutoSetting, R_addr, I_addr, RESP_LEN_10B);
        Send(addrAuto->sendBuf_, addrAuto->sendLen_);

        if (m_ModeVersion >= 2 && first == true) {
            msleep(200);
            Gpio::WriteGpio(GPIO_HIGH);
            first = false;
            Errorf("WriteGpio GPIO_HIGH end.");
        }

        if (!Recv(addrAuto->recvBuf_, addrAuto->recvLen_)) {
            m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
            Errorf("AutoAddressing recv data size %d != %d", addrAuto->recvLen_, RESP_LEN_10B);
            break;
        }

        if (m_ModeVersion < 2 && first == true) {
            Gpio::WriteGpio(GPIO_HIGH);
            first = false;
            Errorf("WriteGpio GPIO_HIGH end.");
        }

        int sensorAddr = addrAuto->recvBuf_[1] | (addrAuto->recvBuf_[2] << 8);
        int respAddr1 = addrAuto->recvBuf_[4] | (addrAuto->recvBuf_[5] << 8);
        int respAddr2 = addrAuto->recvBuf_[6] | (addrAuto->recvBuf_[7] << 8);
        Infof("sensorAddr=%d  respAddr1=%d  respAddr2=%d", sensorAddr, respAddr1, respAddr2);
        if (R_addr + 1 == sensorAddr) {
            m_iRCnt++;
            R_addr++;
        } else if (I_addr + 1 == sensorAddr) {
            m_iICnt++;
            I_addr++;
        } else if (I_addr + 5 == sensorAddr) {
            //this is V sensor,mannul set address
            this_thread::sleep_for(std::chrono::milliseconds(2000));
            auto addrManu = make_shared<XBusPack>(XBUS_AddrManualSetting, sensorAddr, V_addr, RESP_LEN_10B);
            Send(addrManu->sendBuf_, addrManu->sendLen_);

            if (!Recv(addrManu->recvBuf_, addrManu->recvLen_)) {
                m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
                Errorf("AutoAddressing recv data size %d != %d", addrManu->recvLen_, RESP_LEN_10B);
                break;
            }
            V_addr++;
            m_iVCnt++;
        } else {
            Errorf("AutoAddressing data error. recv data:%s.", addrAuto->recvBuf_);
            m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
            break;
        }
    }

    if (m_ePortAddrStatus == PORT_ADDRESSED_OK && (m_iICnt > 0 || m_iRCnt > 0 || m_iVCnt > 0)) {
        m_ePortAddrStatus = PORT_ADDRESSED;
        ClearAlarm();//编址完成后清除所有模块告警灯
    } else {
        m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
    }
    initSensorStatus();
    BatManager::Inst()->SetStatus(BAT_IDLE);
    m_ePortStatus = PORT_FREE;
    int endTime = GetSystemTimeCount();
    if (endTime - startTime > 164) { //超时判断
        return false;
    }

    return true;
}

float XBusPort::MeasureV(int R_index) {
    if (R_index > m_iRCnt) {
        return ERROR_DATA_VALUE;
    }

    auto packet = make_shared<XBusPack>(XBUS_MeasureV, R_index, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("MeasureV V fail.Port:%d Index = %d.", m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }
    unsigned short int iValue = *(unsigned short int *) (packet->recvBuf_ + 4);
    float V;
    V = iValue * 0.01;
    return V;
}

float XBusPort::MeasureR(int R_index) {
    if (R_index > m_iRCnt) {
        return ERROR_DATA_VALUE;
    }
    auto packet = make_shared<XBusPack>(XBUS_MeasureR, R_index, RESP_LEN_8B);
    if (!SendAndRecv(packet, 5000)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }
    unsigned short int iValue = *(unsigned short int *) (packet->recvBuf_ + 4);
    float R = iValue * 0.01;
    return R;
}

float XBusPort::MeasureT(int R_index) {
    if (R_index > m_iRCnt) {
        return ERROR_DATA_VALUE;
    }
    auto packet = make_shared<XBusPack>(XBUS_MeasureT, R_index, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }

    short int iValue = *(short int *) (packet->recvBuf_ + 4);
    float T = iValue * 0.1;
    return T;
}

float XBusPort::MeasureRCal(int R_index) {
    if (R_index > m_iRCnt) {
        return ERROR_DATA_VALUE;
    }
    auto packet = make_shared<XBusPack>(XBUS_MeasureRCal, R_index, RESP_LEN_8B);
    if (!SendAndRecv(packet, 5000)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }

    unsigned short int iValue = *(unsigned short int *) (packet->recvBuf_ + 4);
    float R = iValue * 0.01;
    return R;
}

bool XBusPort::MeasureVandT(int R_index, float &V, float &T) {
    if (R_index > m_iRCnt) {
        return false;
    }
    if (m_ModeVersion >= 2 && m_ModeVersion < 4) {
        auto packet = make_shared<XBusPack>(XBUS_MeasureVandT, R_index, RESP_LEN_10B);
        if (!SendAndRecv(packet)) {
            Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
            V = T = ERROR_DATA_VALUE;
            m_R_ErrorCount++;
            return false;
        }

        m_R_ErrorCount = 0;
        unsigned short int vValue = *(unsigned short int *) (packet->recvBuf_ + 4);
        V = vValue * 0.01;
        short int tValue = *(short int *) (packet->recvBuf_ + 6);
        T = tValue * 0.1;
    } else {
        V = MeasureV(R_index);
        T = MeasureT(R_index);
        if (V <= ERROR_DATA_VALUE+1 && T <= ERROR_DATA_VALUE+1) {
            m_R_ErrorCount++;
        } else {
            m_R_ErrorCount = 0;
        }
    }

    return true;
}

//刷新端口通讯状态，当错误计算小于内阻模块数量两倍时，判断为端口通讯故障
void XBusPort::refreshPortState(int FlashTimeout){
    int timeCnt = GetSystemTimeCount();
    int key = getAlarmKey();
    if (m_R_ErrorCount > 2*m_iRCnt) {//设置告警
        if (m_mapAlarmList.find(key) != m_mapAlarmList.end()) {
            std::vector<T_AlarmCache> &alarmList = m_mapAlarmList[key];
            for (T_AlarmCache &alarmCache : alarmList) {
                if (alarmCache.iAlarmTime > 0 && alarmCache.iRestoreTime == 0) {
                    return;
                }
            }
        }
        T_AlarmCache alarm;
        alarm.iSensorIndex = m_iPortIndex;
        alarm.fAlarmValue = 0;
        alarm.iAlarmTime = timeCnt;
        alarm.iRestoreTime = 0;

        m_mapAlarmList[key].push_back(alarm);
    } else {//恢复告警
        if (m_mapAlarmList.find(key) == m_mapAlarmList.end()) {
           return;
        }
        std::vector<T_AlarmCache> &alarmList = m_mapAlarmList[key];
        for (T_AlarmCache &alarmCache : alarmList) {
            if (alarmCache.iRestoreTime == 0) {
                alarmCache.iRestoreTime = timeCnt;
                break;
            }
        }
    }

    if (timeCnt - m_TimeCount > FlashTimeout || timeCnt < m_TimeCount) {
        updateAlarmTable();
        m_TimeCount = timeCnt;
    }
    return;
}

float XBusPort::MeasureI(int I_index) {
    auto packet = make_shared<XBusPack>(XBUS_MeasureI, I_index + 0x8000, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, I_index);
        if (packet->recvLen_ == 0) {//未接收到任何返回数据
            return ERROR_DATA_VALUE-1;
        }
        return ERROR_DATA_VALUE;
    }

    short int iValue = *(short int *) (packet->recvBuf_ + 4);
    float I = iValue * 0.1;
    return I;
}

float XBusPort::MeasureGV(int GV_index) {
    if (m_ModeVersion < 2 || m_ModeVersion > 3) {
        return ERROR_DATA_VALUE;
    }
    auto packet = make_shared<XBusPack>(XBUS_MeasureGV, GV_index + 0x9000, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, GV_index);
        if (packet->recvLen_ == 0) {//未接收到任何返回数据
            return ERROR_DATA_VALUE-1;
        }
        return ERROR_DATA_VALUE;
    }
    unsigned short int iValue = *(unsigned short int *) (packet->recvBuf_ + 4);
    float v = iValue * 0.1;
    return v;
}

bool XBusPort::ISensorRange(int I_index, float I) {
    auto packet = make_shared<XBusPack>(XBUS_SettingISensorRange, I_index + 0x8000, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, I_index);
        return false;
    }
    return true;
}

bool XBusPort::CaliRSensorRestoreAll(int R_index, float &ret_value) {
    auto packet = make_shared<XBusPack>(XBUS_CalR, R_index, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s R fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return false;
    }

    packet = make_shared<XBusPack>(XBUS_CalV, R_index, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s V fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return false;
    }

    packet = make_shared<XBusPack>(XBUS_CalT, R_index, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s T fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return false;
    }

    ret_value = *(float *) (packet->recvBuf_ + 6);
    return true;
}

bool XBusPort::CaliRSensorRestoreV(int R_index) {
    auto packet = make_shared<XBusPack>(XBUS_CalV, R_index, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return false;
    }
    return true;
}
bool XBusPort::CaliRSensorRestoreT(int R_index) {
    auto packet = make_shared<XBusPack>(XBUS_CalT, R_index, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return false;
    }
    return true;
}
bool XBusPort::CaliRSensorRestoreR(int R_index) {
    auto packet = make_shared<XBusPack>(XBUS_CalR, R_index, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return false;
    }
    return true;
}


bool XBusPort::CaliRSensor(int R_index, E_R_TEST_TYPE test_type, float cali_value, float &ret_value) {
    E_XBUSPROTOCOL eXbusprotocol;
    float factor = 1.0;
    float last_value = ret_value;
    switch (test_type) {
        case TEST_R_R:
            eXbusprotocol = XBUS_CalR;
            //使用14命令读取内阻值
            last_value = MeasureRCal(R_index);
            break;
        case TEST_R_V:
            eXbusprotocol = XBUS_CalV;
            last_value = MeasureV(R_index);
            break;
        case TEST_R_T:
            eXbusprotocol = XBUS_CalT;
            last_value = MeasureT(R_index);
            break;
        default:
            return false;
    }
    if (last_value > 0) {
        factor = cali_value / last_value;
    } else {
        Errorf("last_value error：%f", last_value);
        return false;
    }

    auto packet = make_shared<XBusPack>(eXbusprotocol, R_index, cali_value, factor, RESP_LEN_12B, false);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, R_index);
        return false;
    }

    msleep(3000);
    switch (test_type) {
        case TEST_R_R:
            ret_value = MeasureR(R_index);
            break;
        case TEST_R_V:
            ret_value = MeasureV(R_index);
            break;
        case TEST_R_T:
            ret_value = MeasureT(R_index);
            break;
        default:
            return false;
    }
    return true;
}

bool XBusPort::CaliISensorRestore(int I_index, float &ret_value) {
    auto packet = make_shared<XBusPack>(XBUS_CalI1, I_index + 0x8000, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s XBUS_CalI1 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, I_index);
        return false;
    }

    packet = make_shared<XBusPack>(XBUS_CalI2, I_index + 0x8000, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s XBUS_CalI2 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, I_index);
        return false;
    }

    msleep(1000);
    ret_value = MeasureI(I_index);
    return true;
}

bool XBusPort::CaliISensor(int I_index, E_I_TEST_TYPE test_type, float cali_value, float &ret_value) {
    if (test_type == TEST_I_ZERO) {
        float last_value = MeasureI(I_index);
        if (last_value <= ERROR_DATA_VALUE) {
            Errorf("XBusPort CaliISensor last_value error");
            return false;
        }
        auto packet = make_shared<XBusPack>(XBUS_CalI1, I_index + 0x8000, last_value * 10, 1.0, RESP_LEN_12B, false);
        if (!SendAndRecv(packet)) {
            Errorf("%s XBUS_CalI1 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, I_index);
            return false;
        }
    }
    if (test_type == TEST_I_TWICE) {
        float last_value = MeasureI(I_index);
        if (last_value <= ERROR_DATA_VALUE) {
            Errorf("XBusPort CaliISensor last_value error");
            return false;
        }
        auto packet = make_shared<XBusPack>(XBUS_CalI2, I_index + 0x8000, last_value * 10, cali_value, RESP_LEN_12B, false);
        if (!SendAndRecv(packet)) {
            Errorf("%s XBUS_CalI2 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, I_index);
            return false;
        }
    }

    msleep(3000);
    ret_value = MeasureI(I_index);
    return true;
}


bool XBusPort::CaliVSensorRestore(int V_index, float &ret_value) {
    if (m_ModeVersion < 2 || m_ModeVersion > 3) {
        return false;
    }
    auto packet = make_shared<XBusPack>(XBUS_CalV1, V_index + 0x9000, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s XBUS_CalV1 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, V_index);
        return false;
    }

    packet = make_shared<XBusPack>(XBUS_CalV2, V_index + 0x9000, 0, 1.0, RESP_LEN_12B, true);
    if (!SendAndRecv(packet)) {
        Errorf("%s XBUS_CalV2 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, V_index);
        return false;
    }

    msleep(1000);
    ret_value = MeasureGV(V_index);
    return true;
}

bool XBusPort::CaliVSensor(int V_index, E_I_TEST_TYPE test_type, float cali_value, float &ret_value) {
    if (m_ModeVersion < 2 || m_ModeVersion > 3) {
        return false;
    }
    if (test_type == TEST_I_ZERO) {
        float last_value = MeasureGV(V_index);
        if (last_value <= ERROR_DATA_VALUE) {
            Errorf("XBusPort CaliVSensor last_value error");
            return false;
        }

        auto packet = make_shared<XBusPack>(XBUS_CalV1, V_index + 0x9000, last_value * 10, 1.0, RESP_LEN_12B, false);
        if (!SendAndRecv(packet)) {
            Errorf("%s XBUS_CalV1 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, V_index);
            return false;
        }
    }
    if (test_type == TEST_I_TWICE) {
        float last_value = MeasureGV(V_index);
        if (last_value <= ERROR_DATA_VALUE) {
            Errorf("XBusPort CaliVSensor last_value error");
            return false;
        }
        auto packet = make_shared<XBusPack>(XBUS_CalV2, V_index + 0x9000, last_value * 10, cali_value, RESP_LEN_12B, false);
        if (!SendAndRecv(packet)) {
            Errorf("%s XBUS_CalV2 fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, V_index);
            return false;
        }
    }
    msleep(3000);
    ret_value = MeasureGV(V_index);
    return true;
}

bool XBusPort::SetAlarm(int sensor_index, E_XBUSPROTOCOL cmd_code) {
    auto packet = make_shared<XBusPack>(cmd_code, sensor_index, RESP_LEN_6B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, sensor_index);
        return false;
    }
    return true;
}

bool XBusPort::ClearAlarm() {
    //清除每个内阻模块告警
    auto packet = make_shared<XBusPack>(XBUS_AlarmClear, 0, RESP_LEN_6B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d.", __FUNCTION__, m_iPortIndex);
    }
    return true;
}

bool XBusPort::ClearAlarm(int index) {
    auto packet = make_shared<XBusPack>(XBUS_AlarmClear, index, RESP_LEN_6B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, index);
        return false;
    }
    return true;
}

bool XBusPort::SetIRange(int I_index, float range) {
    auto packet = make_shared<XBusPack>(XBUS_SettingISensorRange, I_index + 0x8000, (int)range, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, I_index);
        return false;
    }
    return true;
}

bool XBusPort::SetVRange(int V_index, float range) {
    if (m_ModeVersion < 2 || m_ModeVersion > 3) {
        return false;
    }
    auto packet = make_shared<XBusPack>(XBUS_SettingVSensorRange, V_index + 0x9000, (int)range, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, V_index);
        return false;
    }

    return true;
}

int XBusPort::GetPortBaudrate() {
    return GetBaudrate();
}

//循环设置每个内阻和电流模块波特率，完成后再修改自身波特率
bool XBusPort::SetPortBaudrate(int newBaudrate, list<string> &errList, int addr) {
    if (GetTransfAddr() > 0)
        return true;

    int baudrateArr[4] = {1200, 2400, 4800, 9600};
    int curBaudrate = GetBaudrate();//当前波特率
    if (newBaudrate == curBaudrate) {
        return true;
    }

    if (m_ePortStatus != PORT_FREE) {
        return false;
    }

    auto setModBaudrate = [&](int index) {
        auto packet = make_shared<XBusPack>(XBUS_SettingBaudrate, index, newBaudrate, RESP_LEN_7B);
        if (!SendAndRecv(packet)) {
            for (int j = 0; j < 4; j++) {//发送失败，判断为本地波特率与模块不符合，循环修改本地波特率，以不同波特率将信息发送出去
                if (baudrateArr[j] == curBaudrate) {
                    continue;
                }
                SetBaudrate(baudrateArr[j]);
                packet->recvLen_ = RESP_LEN_7B;
                if (SendAndRecv(packet)) {
                    SetBaudrate(curBaudrate);
                    return true;
                }
            }
            //发送完之后，重新将波特率修改回来
            SetBaudrate(curBaudrate);
        } else {
            return true;
        }
        return false;
    };

    if (addr > 0) {
        if (!setModBaudrate(addr)) {
            return false;
        }
        SetBaudrate(newBaudrate);
        return true;
    }

    if (addr < 0) {
        SetBaudrate(newBaudrate);
        return true;
    }

    m_ePortStatus = PORT_BUSY;
    //设置每个内阻模块波特率
    for (int i = 1; i <= m_iRCnt; i++) {
        if (!setModBaudrate(i)) {
            Errorf("Set baudrate error. port:%d  rIndex:%d", m_iPortIndex, i);
            string str = "r_" + to_string(m_iPortIndex+1) + "_" + to_string(i);
            errList.push_back(str);
        }
    }

    //设置电流模块波特率，流程与内阻模块一致
    for (int i = 1; i <= m_iICnt; i++) {
        if (!setModBaudrate(i + 0x8000)) {
            Errorf("Set baudrate error. port:%d  iIndex:%d", m_iPortIndex, i);
            string str = "i_" + to_string(m_iPortIndex+1) + "_" + to_string(i);
            errList.push_back(str);
        }
    }

    for (int i = 1; i <= m_iVCnt; i++) {
        if (!setModBaudrate(i + 0x9000)) {
            Errorf("Set baudrate error. port:%d  iIndex:%d", m_iPortIndex, i);
            string str = "v_" + to_string(m_iPortIndex+1) + "_" + to_string(i);
            errList.push_back(str);
        }
    }

    SetBaudrate(newBaudrate);
    m_ePortStatus = PORT_FREE;

    return true;
}

/*--------------------------------获取端口通讯故障告警-----------------------------------------------*/
bool XBusPort::GetAlarmList(std::vector<T_AlarmHistory> &vctAlarm) {
    //实时告警从内存取
    for (auto &iter : m_mapAlarmList) {
        std::vector <T_AlarmCache> &alarms = iter.second;
        T_AlarmHistory alarm;
        alarm.iGroupIndex = XBUS_MAX_GROUP_NUM;
        alarm.iPortIndex = m_iPortIndex;
        alarm.iSensorType = SENSOR_R;
        alarm.iSensorIndex = 0;
        alarm.iAlarmType = ALARM_PORT_COMMUNICATION_EXCEPTION;

        for (T_AlarmCache &alarmCache : alarms) {
            alarm.fAlarmValue = 0;
            alarm.iAlarmTime = alarmCache.iAlarmTime;
            alarm.iRestoreTime = alarmCache.iRestoreTime;
            alarm.iSensorIndex = alarmCache.iSensorIndex;

            vctAlarm.push_back(alarm);
        }
    }
    return true;
}

int XBusPort::getAlarmKey() {
    return (XBUS_MAX_GROUP_NUM << 24) | (m_iPortIndex << 20) | (SENSOR_R << 16) | (0 << 8) |  ALARM_PORT_COMMUNICATION_EXCEPTION;
}

void XBusPort::updateAlarmTable() {
    std::vector<T_AlarmHistory> alarmsHistoryList;
    for (auto &iter : m_mapAlarmList) {
        //先解析key
        T_AlarmHistory alarmHistory;
        alarmHistory.iGroupIndex = XBUS_MAX_GROUP_NUM;
        alarmHistory.iPortIndex = m_iPortIndex;
        alarmHistory.iSensorType = SENSOR_R;
        alarmHistory.iSensorIndex = 0;
        alarmHistory.iAlarmType = ALARM_PORT_COMMUNICATION_EXCEPTION;
        //再解析内容
        std::vector<T_AlarmCache>::iterator acIter = iter.second.begin();
        for (; acIter != iter.second.end(); ) {
            if (acIter->iRestoreTime > 0) {
                alarmHistory.fAlarmValue = acIter->fAlarmValue;
                alarmHistory.iAlarmTime = acIter->iAlarmTime;
                alarmHistory.iRestoreTime = acIter->iRestoreTime;
                alarmHistory.iSensorIndex = acIter->iSensorIndex;
                alarmsHistoryList.push_back(alarmHistory);
                acIter = iter.second.erase(acIter);
            } else {
                ++acIter;
            }
        }
    }
    m_pTableAlarmHistory->SetList(alarmsHistoryList);
}

bool XBusPort::SetModIndex(int type, int index ,int baudrate) {
    int baudrateArr[4] = {1200, 2400, 4800, 9600};
    int curBaudrate = GetBaudrate();//当前波特率
    //设置地址
    short int rcIndex = 0;
    auto packet = make_shared<XBusPack>(XBUS_AddrSeting, index, type, RESP_LEN_10B);
    if (SendAndRecv(packet)) {
        rcIndex = *(short int *) (packet->recvBuf_ + 1);
    } else {
        for (int j = 0; j < 4; j++) {//发送失败，判断为本地波特率与模块不符合，循环修改本地波特率，以不同波特率将信息发送出去
            if (baudrateArr[j] == curBaudrate) {
                continue;
            }
            SetBaudrate(baudrateArr[j]);
            packet->recvLen_ = RESP_LEN_10B;
            if (SendAndRecv(packet)) {
                rcIndex = *(short int *) (packet->recvBuf_ + 1);
                break;
            }
        }
    }

    if (rcIndex == 0) {
        SetBaudrate(curBaudrate);
        Errorf("SetModIndex rcIndex = 0");
        return false;
    }

    //根据波特率判断是否要设置波特率
    if (baudrate > 0) {//设置波特率及地址
        packet = make_shared<XBusPack>(XBUS_SettingBaudrate, rcIndex, baudrate, RESP_LEN_7B);
        if (!SendAndRecv(packet)) {
            SetBaudrate(curBaudrate);
            return false;
        }
    }
    SetBaudrate(curBaudrate);
    return true;
}

int XBusPort::MeasureVersion(int index, int type) {
    switch(type) {
        case 0://内阻模块
            if (index > m_iRCnt) return -1;
            break;
        case 1://电流模块
            if (index > m_iICnt) return -1;
            index += 0x8000;
            break;
        case 2://电压模块
            if (index > m_iVCnt) return -1;
            index += 0x9000;
            break;
        default:
            return -1;
    }
    auto packet = make_shared<XBusPack>(XBUS_GetVersion, index, RESP_LEN_8B);
    if (!SendAndRecv(packet)) {
        Errorf("%s fail.Port:%d Index = %d.", __FUNCTION__, m_iPortIndex, index);
        return -2;
    }
    int version = ((unsigned)(packet->recvBuf_[4]) << 8) | (unsigned)(packet->recvBuf_[5]);
    return version;
}

int XBusPort::UpgradeMode(int addr, int type) {
#ifndef XBAT_X86
    if (m_ePortStatus != PORT_FREE) {
        return -1;
    }
    int curBaudrate = GetBaudrate();//当前波特率
    int baudrateArr[4] = {1200, 2400, 4800, 9600};
    auto sendData = [&](shared_ptr<XBusPack> packet) {
        if (addr == 0) {
            Send(packet->sendBuf_, packet->sendLen_);
            packet->recvLen_ = 0;
            int timeout = 2 * (packet->sendLen_ * 10000) / curBaudrate;
            if (timeout < 500) timeout = 500;
            if (timeout > 2500) timeout = 2500;
            Warnf("Addr 0 UpgradeMode timeout:%d", timeout);
            msleep(timeout);
            return 0;
        } else {
            int count = 3;
            int recLen = packet->recvLen_;
            int timeout = 2 * (packet->sendLen_ * 10000) / curBaudrate;
            if (timeout < 500) timeout = 500;
            if (timeout > 2500) timeout = 2500;

            while (count > 0) {
                if (SendAndRecv(packet, timeout) || recLen == 6 || recLen == 9) {
                    break;
                }
                packet->recvLen_ = recLen;
                count--;
            }
            if (count == 0) {
                Errorf("Addr %d UpgradeMode timeout:%d", addr, timeout);
                return -3;
            }
            Warnf("Addr %d UpgradeMode timeout:%d", addr, timeout);
            return 0;
        }
    };

    if (addr != 0) {
        switch(type) {
            case 0://内阻模块
                if (addr > m_iRCnt) return -1;
                break;
            case 1://电流模块
                if (addr > m_iICnt) return -1;
                addr += 0x8000;
                break;
            case 2://电压模块
                if (addr > m_iVCnt) return -1;
                addr += 0x9000;
                break;
            default:
                return -2;
        }
    }
    m_ePortStatus = PORT_BUSY;

    auto& fm = FirmwareManager::GetInstance();
    auto firmFrm = fm.GetBegin();
    auto args = std::get<0>(firmFrm);
    auto len = std::get<1>(firmFrm);
    auto packet = make_shared<XBusPack>(XBUS_UpgradeMode, addr, args, len, 12);
    int rc = sendData(packet);
    if (rc != 0) {
        m_ePortStatus = PORT_FREE;
        return rc;
    }

    int frmNum = 0;
    while (true) {
        firmFrm = fm.GetData(frmNum);
        args = std::get<0>(firmFrm);
        len = std::get<1>(firmFrm);
        if (args == nullptr) {
            break;
        }
        packet = make_shared<XBusPack>(XBUS_UpgradeMode, addr, args, len, 10);
        rc = sendData(packet);
        if (rc != 0) {
            m_ePortStatus = PORT_FREE;
            return rc;
        }
        frmNum++;
    }

    firmFrm = fm.GetFinish();
    args = std::get<0>(firmFrm);
    len = std::get<1>(firmFrm);
    packet = make_shared<XBusPack>(XBUS_UpgradeMode, addr, args, len, 9);
    rc = sendData(packet);
//    if (rc != 0) return rc;

    firmFrm = fm.GetActive();
    args = std::get<0>(firmFrm);
    len = std::get<1>(firmFrm);
    packet = make_shared<XBusPack>(XBUS_UpgradeMode, addr, args, len, 6);
    rc = sendData(packet);
    msleep(5000);

    m_ePortStatus = PORT_FREE;
#endif
    return 0;
}
