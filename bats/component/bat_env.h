#ifndef BAT_ENV_H
#define BAT_ENV_H

#include "../common/typedef.h"
#include "../common/crc.h"
#include "xbus/ttys.h"
#include "../db/db.h"
#include "../bat_define.h"
#include "../../north_server/north_service.h"

/*-----------------------------电池组 管理单元---------------------------------*/
class XBatEnv {
public:
    XBatEnv();
    ~XBatEnv();

public:
    bool GetEnvStatus(T_EnvStatus &env);
    bool GetEnvThreshold(T_ThresholdEnv &thresholdEnv, bool bReadFromDb= false);
    bool SetEnvThreshold(T_ThresholdEnv thresholdEnv);
    void AutoMeasure();
    bool GetAlarmList(std::vector<T_AlarmHistory> &vctAlarm);
    void SetFlashTimeout(int iFlashTimeout);

private:
    void init();
    void MeasureThreadProcess();
    void updateAlarmCache();
    int getAlarmKey(int portIndex, int sensorType, int sensorIndex, int alarmType);
    void parseAlarmKey(int key, int &groupIndex, int &portIndex, int &sensorType, int &sensorIndex, int &alarmType);
    void updateAlarmTable();
    void updateAlarmState();
    void updateNorth(E_RESOURCE_XBM_TYPE xbmType, float value);
    void gpioSet(int num, const char *valTxt);
    int gpioGet(int num);

private:
    TableThresholdEnv *m_pTableThresholdEnv;
    TableAlarmHistory *m_pTableAlarmHistory;
    T_EnvStatus m_tEnvStatus;
    T_ThresholdEnv m_tThresholdEnv;
    XBatDb *m_configDB;
    XBatDb *m_dataDB;
    NorthService *m_pNorService;
    bool m_bThreadStop;
    map<int, std::vector<T_AlarmCache>> m_mapAlarmList;
    int m_iFlashTimeout;
    int m_TimeCount;
    char nameT1[64];
    char nameT2[64];
};


#endif //XBUS_GROUP_H