#include "xbus_port.h"
#include "../bat_manager.h"

XBusPort *XBusPort::m_pInst[XBUS_MAX_COM_NUM] = {nullptr};

XBusPort::XBusPort(int port_index, int baudrate) : TtyS(port_index, baudrate), Gpio(port_index) {
    m_iPortIndex = port_index;
    m_iRCnt = 0;
    m_iICnt = 0;
    m_iVCnt = 0;
    m_R_ErrorCount = 0;
    m_TimeCount = 0;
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
    m_iRCnt = 0;
    m_iICnt = 0;
    m_iVCnt = 0;
    BatManager::Inst()->SetStatus(BAT_AUTO_ADDRESS);
    Gpio::WriteGpio(GPIO_LOW);
    bool first = true;
    Errorf("AutoAddressing start.");
    while (true) {
        gpio_in_status = Gpio::ReadGpio();
        if (gpio_in_status == GPIO_LOW) {
            m_ePortAddrStatus = PORT_ADDRESSED_OK;
            Errorf("gpio in is low, auto address finish");
            break;
        }
        string send_data = PackAutoAddress(R_addr, I_addr);
        Send(send_data);
        if (first == true) {
            msleep(200);//等待200ms
            Gpio::WriteGpio(GPIO_HIGH);
            first = false;
            Errorf("WriteGpio GPIO_HIGH end.");
        }
        string recv_data;
        Recv(recv_data, RESP_LEN_10B);
        if (recv_data.size() != RESP_LEN_10B * 2) {
            m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
            Errorf("AutoAddressing recv data size %d != %d", recv_data.size(), RESP_LEN_10B * 2);
            break;
        }
        string addr = recv_data.substr(4, 2) + recv_data.substr(2, 2);//recv_data.substr(2, 4);
        string r_addr = recv_data.substr(10, 2) + recv_data.substr(8, 2);// recv_data.substr(8, 4);
        string i_addr = recv_data.substr(14, 2) + recv_data.substr(12, 2);// recv_data.substr(12, 4);

        int sensorAddr = HexStringToInt(addr);
        int respAddr1 = HexStringToInt(r_addr);
        int respAddr2 = HexStringToInt(i_addr);
        Debugf("sensorAddr=%d  respAddr1=%d  respAddr2=%d", sensorAddr, respAddr1, respAddr2);
        if (R_addr + 1 == sensorAddr) {
            m_iRCnt++;
            R_addr++;
        } else if (I_addr + 1 == sensorAddr) {
            m_iICnt++;
            I_addr++;
        } else if (I_addr + 5 == sensorAddr) {
            //this is V sensor,mannul set address
            this_thread::sleep_for(std::chrono::milliseconds(2000));
            send_data = PackManualAddress(XBUS_AddrManualSetting, sensorAddr, V_addr);
            Send(send_data);

            string recvAck;
            Recv(recvAck, RESP_LEN_10B);
            if (recvAck.size() != RESP_LEN_10B * 2) {
                m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
                Errorf("AutoAddressing recv data size %d != %d", recvAck.size(), RESP_LEN_10B * 2);
                break;
            }
            V_addr++;
            m_iVCnt++;
        } else {
            Errorf("AutoAddressing data error. recv data:%s.", recv_data.c_str());
            m_ePortAddrStatus = PORT_ADDRESSED_FAIL;
            break;
        }
    }
    if (m_ePortAddrStatus == PORT_ADDRESSED_OK && (m_iICnt > 0 || m_iRCnt > 0)) {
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
    string send_data = PackMeasure(R_index, XBUS_MeasureV);
    char recv_data[RESP_LEN_8B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_8B)) {
        Errorf("MeasureV V fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }
    unsigned short int iValue = *(unsigned short int *) (recv_data + 4);
    float V = iValue * 0.01;
    return V;
}

float XBusPort::MeasureR(int R_index) {
    if (R_index > m_iRCnt) {
        return ERROR_DATA_VALUE;
    }
    string send_data = PackMeasure(R_index, XBUS_MeasureR);
    char recv_data[RESP_LEN_8B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_8B, 5000)) {
        Errorf("MeasureR R fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }
    unsigned short int iValue = *(unsigned short int *) (recv_data + 4);
    float R = iValue * 0.01;
    return R;
}

float XBusPort::MeasureT(int R_index) {
    if (R_index > m_iRCnt) {
        return ERROR_DATA_VALUE;
    }
    string send_data = PackMeasure(R_index, XBUS_MeasureT);
    char recv_data[RESP_LEN_8B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_8B)) {
        Errorf("MeasureT T fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }
    short int iValue = *(short int *) (recv_data + 4);
    float T = iValue * 0.1;
    return T;
}

float XBusPort::MeasureRCal(int R_index) {
    if (R_index > m_iRCnt) {
        return ERROR_DATA_VALUE;
    }
    string send_data = PackMeasure(R_index, XBUS_MeasureRCal);
    char recv_data[RESP_LEN_8B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_8B, 5000)) {
        Errorf("MeasureRCal RCal fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return ERROR_DATA_VALUE;
    }

    unsigned short int iValue = *(unsigned short int *) (recv_data + 4);
    float R = iValue * 0.01;
    return R;
}

bool XBusPort::MeasureVandT(int R_index, float &V, float &T) {
    if (R_index > m_iRCnt) {
        return false;
    }
    string send_data = PackMeasure(R_index, XBUS_MeasureVandT);
    char recv_data[RESP_LEN_10B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_10B)) {
        Errorf("MeasureVandT VandT fail.Port:%d Index = %d", m_iPortIndex, R_index);
        V = T = ERROR_DATA_VALUE;
        m_R_ErrorCount++;
        return false;
    }
    m_R_ErrorCount = 0;
    unsigned short int vValue = *(unsigned short int *) (recv_data + 4);
    V = vValue * 0.01;
    short int tValue = *(short int *) (recv_data + 6);
    T = tValue * 0.1;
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
    string send_data = PackMeasure(I_index + 0x8000, XBUS_MeasureI);
    if (send_data.size() == 0) {
        return ERROR_DATA_VALUE;
    }

    char recv_data[RESP_LEN_8B + 1] = {0};
    bool err = SendAndRecv(send_data, recv_data, RESP_LEN_8B);
    if (!err) {
        Errorf("MeasureI I fail.Port:%d Index = %d", m_iPortIndex, I_index);
        if (recv_data[0] == 0) {//未接收到任何返回数据
            return ERROR_DATA_VALUE-1;
        }
        return ERROR_DATA_VALUE;
    }
    short int iValue = *(short int *) (recv_data + 4);
    float I = iValue * 0.1;
    return I;
}

float XBusPort::MeasureGV(int GV_index) {
    string send_data = PackMeasure(GV_index + 0x9000, XBUS_MeasureGV);
    if (send_data.size() == 0) {
        return ERROR_DATA_VALUE;
    }
    char recv_data[RESP_LEN_8B + 1] = {0};
    bool err = SendAndRecv(send_data, recv_data, RESP_LEN_8B);
    if (!err) {
        Errorf("MeasureGV GV fail.Port:%d Index = %d", m_iPortIndex, GV_index);
        if (recv_data[0] == 0) {//未接收到任何返回数据
            return ERROR_DATA_VALUE-1;
        }
        return ERROR_DATA_VALUE;
    }
    unsigned short int iValue = *(unsigned short int *) (recv_data + 4);
    float v = iValue * 0.1;
    return v;
}

bool XBusPort::ISensorRange(int I_index, float I) {
    string send_data = PackMeasure(I_index + 0x8000, XBUS_SettingISensorRange);
    char recv_data[RESP_LEN_8B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_8B)) {
        Errorf("ISensorRange IR fail.Port:%d Index = %d", m_iPortIndex, I_index);
        return false;
    }
    return true;
}

bool XBusPort::CaliRSensorRestoreAll(int R_index, float &ret_value) {
    char recv_data[RESP_LEN_12B + 1] = {0};
    string send_data = PackCalibration(R_index, XBUS_CalR, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliRSensorRestore R fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return false;
    }

    memset(recv_data, 0, RESP_LEN_12B + 1);
    send_data = PackCalibration(R_index, XBUS_CalV, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliRSensorRestore V fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return false;
    }

    memset(recv_data, 0, RESP_LEN_12B + 1);
    send_data = PackCalibration(R_index, XBUS_CalT, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliRSensorRestore T fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return false;
    }
    ret_value = *(float *) (recv_data + 6);
    return true;
}

bool XBusPort::CaliRSensorRestoreV(int R_index) {
    char recv_data[RESP_LEN_12B + 1] = {0};
    string send_data = PackCalibration(R_index, XBUS_CalV, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliRSensorRestoreV fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return false;
    }
    return true;
}
bool XBusPort::CaliRSensorRestoreT(int R_index) {
    char recv_data[RESP_LEN_12B + 1] = {0};
    string send_data = PackCalibration(R_index, XBUS_CalT, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliRSensorRestoreT fail.Port:%d Index = %d", m_iPortIndex, R_index);
        return false;
    }
    return true;
}
bool XBusPort::CaliRSensorRestoreR(int R_index) {
    char recv_data[RESP_LEN_12B + 1] = {0};
    string send_data = PackCalibration(R_index, XBUS_CalR, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliRSensorRestoreR fail.Port:%d Index = %d", m_iPortIndex, R_index);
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

    string send_data = PackCalibration(R_index, eXbusprotocol, cali_value, factor, false);
    char recv_data[RESP_LEN_12B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliRSensor fail. type：%d", (int) test_type);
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
    char recv_data[RESP_LEN_12B + 1] = {0};
    I_index += 0x8000;
    string send_data = PackCalibration(I_index, XBUS_CalI1, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliISensorRestore XBUS_CalI1 fail");
        return false;
    }

    memset(recv_data, 0, RESP_LEN_12B + 1);
    send_data = PackCalibration(I_index, XBUS_CalI2, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliISensorRestore XBUS_CalI2 fail");
        return false;
    }

    msleep(1000);
    I_index -= 0x8000;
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
        string send_data = PackCalibration(I_index + 0x8000, XBUS_CalI1, last_value * 10, 1);
        char recv_data[RESP_LEN_12B + 1] = {0};
        if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
            Errorf("XBusPort CaliISensor XBUS_CalI1 error");
            return false;
        }
    }
    if (test_type == TEST_I_TWICE) {
        float last_value = MeasureI(I_index);
        if (last_value <= ERROR_DATA_VALUE) {
            Errorf("XBusPort CaliISensor last_value error");
            return false;
        }
        string send_data = PackCalibration(I_index + 0x8000, XBUS_CalI2, last_value * 10, cali_value);
        char recv_data[RESP_LEN_12B + 1] = {0};
        if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
            Errorf("XBusPort CaliISensor XBUS_CalI2 error");
            return false;
        }
    }

    msleep(3000);
    ret_value = MeasureI(I_index);
    return true;
}


bool XBusPort::CaliVSensorRestore(int I_index, float &ret_value) {
    char recv_data[RESP_LEN_12B + 1] = {0};
    I_index += 0x9000;
    string send_data = PackCalibration(I_index, XBUS_CalV1, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliVSensorRestore XBUS_CalV1 fail");
        return false;
    }

    memset(recv_data, 0, RESP_LEN_12B + 1);
    send_data = PackCalibration(I_index, XBUS_CalV2, 0, 1.0, true);
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
        Errorf("CaliISensorRestore XBUS_CalV2 fail");
        return false;
    }

    msleep(1000);
    I_index -= 0x9000;
    ret_value = MeasureGV(I_index);
    return true;
}

bool XBusPort::CaliVSensor(int I_index, E_I_TEST_TYPE test_type, float cali_value, float &ret_value) {
    if (test_type == TEST_I_ZERO) {
        float last_value = MeasureGV(I_index);
        if (last_value <= ERROR_DATA_VALUE) {
            Errorf("XBusPort CaliVSensor last_value error");
            return false;
        }
        string send_data = PackCalibration(I_index + 0x9000, XBUS_CalV1, last_value * 10, 1);
        char recv_data[RESP_LEN_12B + 1] = {0};
        if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
            Errorf("XBusPort CaliVSensor XBUS_CalI1 error");
            return false;
        }
    }
    if (test_type == TEST_I_TWICE) {
        float last_value = MeasureGV(I_index);
        if (last_value <= ERROR_DATA_VALUE) {
            Errorf("XBusPort CaliVSensor last_value error");
            return false;
        }
        string send_data = PackCalibration(I_index + 0x9000, XBUS_CalV2, last_value * 10, cali_value);
        char recv_data[RESP_LEN_12B + 1] = {0};
        if (!SendAndRecv(send_data, recv_data, RESP_LEN_12B)) {
            Errorf("XBusPort CaliVSensor XBUS_CalI2 error");
            return false;
        }
    }
    msleep(3000);
    ret_value = MeasureGV(I_index);
    return true;
}

bool XBusPort::SetAlarm(int sensor_index, E_XBUSPROTOCOL cmd_code) {
    string send_data = PackAlarmSet(sensor_index, cmd_code);
    char recv_data[RESP_LEN_6B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_6B)) {
        Errorf("SetAlarm error, sensorIndex:%d", sensor_index);
        return false;
    }
    return true;
}

bool XBusPort::ClearAlarm() {
    //清除每个内阻模块告警
    string send_data = "AB0000B0B253";
    char recv_data[RESP_LEN_6B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_6B)) {
        Errorf("ClearAlarm error.");
    }
    return true;
}

bool XBusPort::ClearAlarm(int index) {
    string send_data = PackAlarmClear(index);
    if (send_data.size() == 0) {
        return false;//组包失败
    }
    char recv_data[RESP_LEN_6B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_6B)) {
        Errorf("ClearAlarm error.index:%d", index);
        return false;
    }
    return true;
}

bool XBusPort::SetIRange(int I_index, float range) {
    string send_data = PackISensorRange(I_index + 0x8000, range);
    if (send_data.size() == 0) {
        return false;
    }
    char recv_data[RESP_LEN_8B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_8B)) {
        Errorf("XBusPort SetIRange error");
        return false;
    }
    return true;
}

bool XBusPort::SetVRange(int I_index, float range) {
    string send_data = PackVSensorRange(I_index + 0x9000, range);
    if (send_data.size() == 0) {
        return false;
    }
    char recv_data[RESP_LEN_8B + 1] = {0};
    if (!SendAndRecv(send_data, recv_data, RESP_LEN_8B)) {
        Errorf("XBusPort SetIRange error");
        return false;
    }
    return true;
}

int XBusPort::GetPortBaudrate() {
    return GetBaudrate();
}

//循环设置每个内阻和电流模块波特率，完成后再修改自身波特率
bool XBusPort::SetPortBaudrate(int baudrate, list<string> &errList) {
    int baudrateArr[4] = {1200, 2400, 4800, 9600};
    int curBaudrate = GetBaudrate();//当前波特率
    if (baudrate == curBaudrate) {
        return true;
    }

    if (m_ePortStatus != PORT_FREE) {
        return false;
    }

    auto setModBaudrate = [&](int index) {
        string send_data = PackSettingBaudrate(index, baudrate);
        char recv_data[RESP_LEN_7B + 1] = {0};

        if (!SendAndRecv(send_data, recv_data, RESP_LEN_7B)) {
            for (int j = 0; j < 4; j++) {//发送失败，判断为本地波特率与模块不符合，循环修改本地波特率，以不同波特率将信息发送出去
                if (baudrateArr[j] == curBaudrate) {
                    continue;
                }
                SetBaudrate(baudrateArr[j]);
                memset(recv_data, 0, RESP_LEN_7B + 1);
                if (SendAndRecv(send_data, recv_data, RESP_LEN_7B)) {
                    SetBaudrate(curBaudrate);
                    return true;
                }
                Errorf("SetModIndex sendMsg:%s   recvMsg:error", send_data.c_str());
            }
            //发送完之后，重新将波特率修改回来
            SetBaudrate(curBaudrate);
        } else {
            return true;
        }
        return false;
    };

    m_ePortStatus = PORT_BUSY;
    //设置每个内阻模块波特率
    for (int i = 1; i <= m_iRCnt; i++) {
        if (!setModBaudrate(i)) {
            Errorf("SetPortBaudrate Error. port:%d  rIndex:%d", m_iPortIndex, i);
            string str = "r_" + to_string(m_iPortIndex+1) + "_" + to_string(i);
            errList.push_back(str);
        }
    }

    //设置电流模块波特率，流程与内阻模块一致
    for (int i = 1; i <= m_iICnt; i++) {
        if (!setModBaudrate(i + 0x8000)) {
            Errorf("SetPortBaudrate Error. port:%d  iIndex:%d", m_iPortIndex, i);
            string str = "i_" + to_string(m_iPortIndex+1) + "_" + to_string(i);
            errList.push_back(str);
        }
    }

    for (int i = 1; i <= m_iVCnt; i++) {
        if (!setModBaudrate(i + 0x9000)) {
            Errorf("SetPortBaudrate Error. port:%d  iIndex:%d", m_iPortIndex, i);
            string str = "v_" + to_string(m_iPortIndex+1) + "_" + to_string(i);
            errList.push_back(str);
        }
    }

    SetBaudrate(baudrate);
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
    //组包
    string send_data = PackSettingModIndex(index, type);
    if (send_data.size() == 0) {
        return false;//组包失败
    }
    char recv_data[RESP_LEN_10B + 1] = {0};
    bool bRet = SendAndRecv(send_data, recv_data, RESP_LEN_10B);
    short int rcIndex = 0;
    if (bRet) {
        rcIndex = *(short int *) (recv_data + 1);
    } else {
        for (int j = 0; j < 4; j++) {//发送失败，判断为本地波特率与模块不符合，循环修改本地波特率，以不同波特率将信息发送出去
            if (baudrateArr[j] == curBaudrate) {
                continue;
            }
            SetBaudrate(baudrateArr[j]);
            memset(recv_data, 0, RESP_LEN_10B + 1);
            if (SendAndRecv(send_data, recv_data, RESP_LEN_10B)) {
                rcIndex = *(short int *) (recv_data + 1);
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
        send_data = PackSettingBaudrate(rcIndex, baudrate);
        if (send_data.size() == 0) {
            return false;//组包失败
        }
        memset(recv_data, 0, RESP_LEN_10B + 1);
        if (!SendAndRecv(send_data, recv_data, RESP_LEN_7B)) {
            SetBaudrate(curBaudrate);
            return false;
        }
    }
    SetBaudrate(curBaudrate);
    return true;
}