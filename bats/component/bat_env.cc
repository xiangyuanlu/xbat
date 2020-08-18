#include <thread>
#include <unistd.h>
#include <stdlib.h>
#include "bat_env.h"
#include "../bat_manager.h"

XBatEnv::XBatEnv() {
    init();
}

XBatEnv::~XBatEnv() {
    m_bThreadStop = true;
    msleep(3000);
}

void XBatEnv::init() {
    m_iFlashTimeout = 300;
    m_pNorService = NorthService::Inst();
    m_TimeCount = GetSystemTimeCount();
    m_configDB = XBatDb::Inst(DB_CONFIG);
    m_dataDB = XBatDb::Inst(DB_DATA);
    m_tThresholdEnv.fTEnvMax = ERROR_DATA_VALUE;
    m_pTableThresholdEnv = dynamic_cast<TableThresholdEnv *>(m_configDB->GetTable(TABLE_ThresholdEnv));
    m_pTableAlarmHistory = dynamic_cast<TableAlarmHistory *>(m_dataDB->GetTable(TABLE_AlarmHistory));
    m_tThresholdEnv.iRelay = 0;
    m_tThresholdEnv.bTEnvMax = true;
    m_tThresholdEnv.bTEnvMin = true;
    m_pTableThresholdEnv->Get(m_tThresholdEnv);
    m_tEnvStatus.fT1 = ERROR_DATA_VALUE;
    m_tEnvStatus.fT2 = ERROR_DATA_VALUE;

    char buffer[64];
    //查找温度w1总线设备
    int fd = open("/sys/bus/w1/devices/w1_bus_master1/w1_master_slaves", O_RDONLY);
    if (fd >= 0) {
        int len = read(fd, buffer, 64);
        buffer[15] = 0;
        memset(nameT1, 0, 64);
        sprintf(nameT1, "/sys/bus/w1/devices/w1_bus_master1/%s/w1_slave", buffer);
        close(fd);
    }
    //查找温度w2总线设备
    fd = open("/sys/bus/w1/devices/w1_bus_master2/w1_master_slaves", O_RDONLY);
    if (fd >= 0) {
        int len = read(fd, buffer, 64);
        buffer[15] = 0;
        memset(nameT2, 0, 64);
        sprintf(nameT2, "/sys/bus/w1/devices/w1_bus_master2/%s/w1_slave", buffer);
        close(fd);
    }

    //启动采集线程
    m_bThreadStop = false;
    std::thread tDataMeasure(&XBatEnv::MeasureThreadProcess, this);
    tDataMeasure.detach();
}

bool XBatEnv::GetEnvThreshold(T_ThresholdEnv &thresholdEnv, bool bReadFromDb) {
    if (bReadFromDb) {
        auto err = m_pTableThresholdEnv->Get(m_tThresholdEnv);
        if (err != true) {
            Errorf("GetEnvThreshold from database fail.");
            return err;
        }
    }
    thresholdEnv = m_tThresholdEnv;
    return true;
}

bool XBatEnv::SetEnvThreshold(T_ThresholdEnv thresholdEnv) {
    m_tThresholdEnv = thresholdEnv;
    m_pTableThresholdEnv->Set(m_tThresholdEnv);
    if (m_tThresholdEnv.iRelay == 0) {
        //取消关联时，将告警灯关闭
        gpioSet(226, "0"); // to 0
        gpioSet(97, "0");
        gpioSet(98, "1");
        msleep(20);
        gpioSet(98, "0");
    }
    return true;
}

bool XBatEnv::GetEnvStatus(T_EnvStatus &env) {
    env = m_tEnvStatus;
    return true;
}

//采集温湿度计
void XBatEnv::AutoMeasure() {
    char buffer[128];
    int fd = open(nameT1, O_RDONLY);
    if (fd > 0) {
        int length = read(fd, buffer, 128);
        for (int i = length - 2; i >= 0; i--) {
            if (buffer[i] == 't' && buffer[i + 1] == '=') {
                int temp = (buffer[i + 2] - '0') * 10000 + (buffer[i + 3] - '0') * 1000 + (buffer[i + 4] - '0') * 100 + (buffer[i + 5] - '0') * 10 + (buffer[i + 6] - '0') * 1;
                m_tEnvStatus.fT1 = temp * 0.001;
                updateNorth(Res_XBM_Temp1, m_tEnvStatus.fT1);
                break;
            }
        }
        close(fd);
    }

    fd = open(nameT2, O_RDONLY);
    if (fd > 0) {
        int length = read(fd, buffer, 128);
        for (int i = length - 2; i >= 0; i--) {

            if (buffer[i] == 't' && buffer[i + 1] == '=') {
                int temp = (buffer[i + 2] - '0') * 10000 + (buffer[i + 3] - '0') * 1000 + (buffer[i + 4] - '0') * 100 + (buffer[i + 5] - '0') * 10 + (buffer[i + 6] - '0') * 1;
                m_tEnvStatus.fT2 = temp * 0.001;
                updateNorth(Res_XBM_Temp2, m_tEnvStatus.fT2);
                break;
            }
        }
        close(fd);
    }
}

void XBatEnv::MeasureThreadProcess() {
    while (true) {
        if (m_bThreadStop) {
            break;
        }

        AutoMeasure();
        updateAlarmCache();
        std::this_thread::sleep_for(std::chrono::seconds(5));
        updateAlarmState();
        updateNorth( Res_XBM_RelayState, gpioGet(226));
    }

    Errorf("XBatEnv threadStop");
}

//整理测量结果
void XBatEnv::updateAlarmCache() {
    //未设置阀值
    if (m_tThresholdEnv.bTEnvMin) {
        return;
    }

    int timeCnt = GetSystemTimeCount();
    //设置告警
    auto setAlarm = [&](int index = -1, int key, float alarmValue) {
        if (m_mapAlarmList.find(key) != m_mapAlarmList.end()) {
            std::vector <T_AlarmCache> &alarmList = m_mapAlarmList[key];
            for (T_AlarmCache &alarmCache : alarmList) {
                if (alarmCache.iAlarmTime > 0 && alarmCache.iRestoreTime == 0) {
                    return;
                }
            }
        }
        T_AlarmCache alarm;
        alarm.iSensorIndex = index;
        alarm.fAlarmValue = alarmValue;
        alarm.iAlarmTime = timeCnt;
        alarm.iRestoreTime = 0;

        m_mapAlarmList[key].push_back(alarm);
    };
    //恢复告警
    auto restoreAlarm = [&](int key) {
        if (m_mapAlarmList.find(key) != m_mapAlarmList.end()) {
            std::vector <T_AlarmCache> &alarmList = m_mapAlarmList[key];
            for (T_AlarmCache &alarmCache : alarmList) {
                if (alarmCache.iRestoreTime == 0) {
                    alarmCache.iRestoreTime = timeCnt;
                    break;
                }
            }
        }
    };

    int alarmCount = 0;
    auto checkAlarm = [&](int envIndex, float &value, float &threshold, bool isLarge, E_ALARM_TYPE alarmType) {
        bool isAlarm = false;
        if (value <= ERROR_DATA_VALUE) {
            return isAlarm;
        }
        int key = getAlarmKey(envIndex, SENSOR_R, 0, alarmType);
        if (isLarge) {
            if (value > threshold) {
                isAlarm = true;
            }
        } else {
            if (value < threshold) {
                isAlarm = true;
            }
        }
        if (isAlarm) {
            alarmCount++;
            setAlarm(envIndex, key, value);
        } else {
            restoreAlarm(key);
        }
        return isAlarm;
    };

    checkAlarm(1, m_tEnvStatus.fT1, m_tThresholdEnv.fTEnvMax, true, ALARM_T_ENV_TOO_LARGE);
    checkAlarm(1, m_tEnvStatus.fT1, m_tThresholdEnv.fTEnvMin, false, ALARM_T_ENV_TOO_SMALL);
    checkAlarm(2, m_tEnvStatus.fT2, m_tThresholdEnv.fTEnvMax, true, ALARM_T_ENV_TOO_LARGE);
    checkAlarm(2, m_tEnvStatus.fT2, m_tThresholdEnv.fTEnvMin, false, ALARM_T_ENV_TOO_SMALL);

    //每5个小时刷一次告警列表
    if (timeCnt - m_TimeCount > m_iFlashTimeout || timeCnt < m_TimeCount) {
        m_TimeCount = timeCnt;
        updateAlarmTable();
    }
}

/*--------------------------------获取告警列表-----------------------------------------------*/
bool XBatEnv::GetAlarmList(std::vector <T_AlarmHistory> &vctAlarm) {
    //实时告警从内存取
    for (auto &iter : m_mapAlarmList) {
        std::vector <T_AlarmCache> &alarms = iter.second;
        T_AlarmHistory alarm;
        parseAlarmKey(iter.first, alarm.iGroupIndex, alarm.iPortIndex, alarm.iSensorType, alarm.iSensorIndex, alarm.iAlarmType);
        for (T_AlarmCache &alarmCache : alarms) {
            alarm.fAlarmValue = alarmCache.fAlarmValue;
            alarm.iAlarmTime = alarmCache.iAlarmTime;
            alarm.iRestoreTime = alarmCache.iRestoreTime;
            alarm.iSensorIndex = alarmCache.iSensorIndex;

            vctAlarm.push_back(alarm);
        }
    }
    return true;
}

int XBatEnv::getAlarmKey(int portIndex, int sensorType, int sensorIndex, int alarmType) {
    return (XBUS_MAX_GROUP_NUM << 24) | (portIndex << 20) | (sensorType << 16) | (sensorIndex << 8) | alarmType;
}

void XBatEnv::parseAlarmKey(int key, int &groupIndex, int &portIndex, int &sensorType, int &sensorIndex, int &alarmType) {
    groupIndex = (key & 0xFF000000) >> 24;
    portIndex = (key & 0x00F00000) >> 20;
    sensorType = (key & 0x000F0000) >> 16;
    sensorIndex = (key & 0x0000FF00) >> 8;
    alarmType = (key & 0x000000FF);
}


void XBatEnv::updateAlarmTable() {
    std::vector <T_AlarmHistory> alarmsHistoryList;
    for (auto &iter : m_mapAlarmList) {
        //先解析key
        T_AlarmHistory alarmHistory;
        parseAlarmKey(iter.first, alarmHistory.iGroupIndex, alarmHistory.iPortIndex, alarmHistory.iSensorType, alarmHistory.iSensorIndex, alarmHistory.iAlarmType);
        //再解析内容
        std::vector<T_AlarmCache>::iterator acIter = iter.second.begin();
        for (; acIter != iter.second.end();) {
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

void XBatEnv::updateAlarmState() {
    if (m_tThresholdEnv.iRelay == 0) {
        return;
    }

    std::vector <T_AlarmHistory> vctAlarm;
    BatManager *pBatMng = BatManager::Inst();
    //查询所有组
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        XBatGroup *pGroup = pBatMng->GetGroup(i);
        if (pGroup != nullptr) {
            pGroup->GetAlarmList(vctAlarm);
        }
    }

    //查询环境告警
    bool isAlarm = false;
    GetAlarmList(vctAlarm);
    for (T_AlarmHistory &alarm : vctAlarm) {
        if (alarm.iRestoreTime == 0) {
            isAlarm = true;
            break;
        }
    }

    if (isAlarm) {
        gpioSet(226, "1"); // to 1
        gpioSet(97, "0");
        gpioSet(98, "1");
        msleep(20);
        gpioSet(98, "0");
    } else {
        gpioSet(226, "0"); // to 0
        gpioSet(97, "0");
        gpioSet(98, "1");
        msleep(20);
        gpioSet(98, "0");
    }
}

void XBatEnv::SetFlashTimeout(int iFlashTimeout) {
    m_iFlashTimeout = iFlashTimeout;
}

void XBatEnv::updateNorth(E_RESOURCE_XBM_TYPE xbmType, float value) {
    string resource_id = "0_0_" + to_string(xbmType);
    string buf_s = "";
    char buf[50] = {0};
    switch (xbmType) {
        case Res_XBM_RelayState:
        {
            int temp = value;
            sprintf(buf, "%d", temp);
            buf_s = buf;
            break;
        }
        case Res_XBM_Temp1:
        case Res_XBM_Temp2:
            sprintf(buf, "%.2f", value);
            buf_s = buf;
            break;
        default:
            break;
    }
    if (buf_s != "") {
        string buf_s = buf;
        m_pNorService->UpdateValue(resource_id, buf_s);
    }
}

void XBatEnv::gpioSet(int num, const char *valTxt) {

    char name[64];
    char buffer[64];
    sprintf(name, "/sys/class/gpio/gpio%d/value", num);
    if (access(name, F_OK) != 0) {
        int fd = open("/sys/class/gpio/export", O_WRONLY);
        if (fd >= 0) {
            sprintf(buffer, "%d", num);
            write(fd, buffer, strlen(buffer));
            close(fd);

            sprintf(buffer, "/sys/class/gpio/gpio%d/direction", num);
            fd = open(buffer, O_WRONLY);
            if (fd >= 0) {
                write(fd, "out", 4);
                close(fd);
            }
        }
    }

    int fd = open(name, O_WRONLY);
    if (fd > 0) {
        write(fd, valTxt, strlen(valTxt));
        close(fd);
    }

}

int XBatEnv::gpioGet(int num) {

    char name[64];
    char buffer[64];
    sprintf(name, "/sys/class/gpio/gpio%d/value", num);
    if (access(name, F_OK) != 0) {
        int fd = open("/sys/class/gpio/export", O_WRONLY);
        if (fd >= 0) {
            sprintf(buffer, "%d", num);
            write(fd, buffer, strlen(buffer));
            close(fd);

            sprintf(buffer, "/sys/class/gpio/gpio%d/direction", num);
            fd = open(buffer, O_WRONLY);
            if (fd >= 0) {
                write(fd, "out", 4);
                close(fd);
            }
        }
    }

    int fd = open(name, O_RDONLY);
    if (fd > 0) {
        read(fd, buffer, 3);
        close(fd);

        return buffer[0] == '0' ? 0 : 1;
    }

    return -1;
}


