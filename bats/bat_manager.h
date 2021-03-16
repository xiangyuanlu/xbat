#ifndef BAT_MANAGER_H
#define BAT_MANAGER_H

#include "component/bat_group.h"
#include "component/bat_env.h"
#include "component/bat_system.h"
#include "../xbat_define.h"
#include "../db/db.h"

class BatManager {
public:
    static BatManager *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }

        std::unique_lock<std::mutex> lock(m_mutex);
        if (m_pInst == nullptr) {
            m_pInst = new BatManager();
        }
        return m_pInst;
    }
    int GroupCnt();
    bool AddGroup(int groupIndex);
    bool DeleteGroup(int groupIndex);
    XBatGroup *GetGroup(int groupIndex);

    bool GetEnvStatus(T_EnvStatus &env);
    bool GetEnvThreshold(T_ThresholdEnv &thresholdEnv, bool bReadFromDb = true);
    bool SetEnvThreshold(T_ThresholdEnv thresholdEnv);
    bool GetEnvAlarmList(std::vector<T_AlarmHistory> &vctAlarm);
    bool GetHistoryAlarmList(std::vector<T_AlarmHistory> &vctAlarm, int start_time, int end_time, S_Page &page);

    bool GetWhiteList(std::vector<T_WhiteList> &vctWhiteList);
    bool GetWhiteList(std::vector<T_WhiteList> &vctWhiteList, int pageStart, int pageSize, int& iTotal);
    bool SetWhiteList(T_WhiteList tWhiteList);
    bool DelAllWhiteList();
    bool DelWhiteList(T_WhiteList tWhiteList);
    bool GetXbusInfo(T_XbusInfo &tXbusInfo);
    bool SetXbusInfo(T_XbusInfo tXbusInfo);
    bool SaveThresholdCsv(const string& path);
    bool LoadThresholdCsv(const string& path);
    bool DeleteGroupByPort(int port);
    bool SaveAlarmCsv(const string& path, int start_time, int end_time,int groupIndex);

    void SetStatus(E_BAT_STATUS batStatus);
    E_BAT_STATUS GetStatus();

    void SetFlashTimeout(int timeout, int periodOnDischargeTime, int iPeriodOnOtherTime, int historyDataLimit);
    void Restore();

    /*-----------------------------North Api begin-----------------------------*/
    bool GetNorthInterface(T_NorthInterface &tNorthInterface);
    bool SetNorthInterface(T_NorthInterface tNorthInterface);

    bool GetSnmpConfig(T_Snmp &tSnmp);
    bool SetSnmpConfig(const T_Snmp &tSnmp);
    bool GetModbusTcpConfig(T_ModbusTcp &tModbusTcp);
    bool SetModbusTcpConfig(const T_ModbusTcp &tModbusTcp);
    bool GetModbusRtuConfig(T_ModbusRtu &tModbusRtu);
    bool SetModbusRtuConfig(const T_ModbusRtu &tModbusRtu);
    /*-----------------------------North Api end-----------------------------*/

    //HistoryData Api
    bool GetGroupHistoryList(string &dataStr, int start_time, int end_time, vector<string> &groups, int type, int &data_cnt, int &total);
    bool ExportGroupHistory(map<unsigned int, vector<T_GroupHistoryData>> &mHistory, int start_time, int end_time, vector<string> &groups, int type);
    bool GetBatHistoryList(string &dataStr, int start_time, int end_time, vector<string> &bats, int type, int &data_cnt, int &total);
    bool ExportBatHistory(map<unsigned int, vector<T_BatHistoryData>> &mHistory, int start_time, int end_time, vector<string> &bats, int type);

    bool GetWorkingStatus();
    void GetXbatCapacity();
    void GetRemainingTime();

    //time sync
    void StartTimeSync();
    void StopTimeSync();

private:
    static BatManager *m_pInst;
    static mutex m_mutex;
    BatManager();
    ~BatManager();
    void init();

    string getResourceId(E_RESOURCE_XBM_TYPE batType);
    void updateNorth(E_RESOURCE_XBM_TYPE batType, float value);
private:
    E_DB_TYPE m_eDbType;
    XBatGroup *m_pGroup[XBUS_MAX_GROUP_NUM];
    XBatEnv *m_pXBatEnv;
    XBatSystem *m_pXBatSystem;
    XBatNorth *m_pXBatNorth;
    E_BAT_STATUS m_eStatus;
    XBatDb *m_dbConfig;
    XBatDb *m_dbData;
    int m_iFlashTimeout;
    int m_iPeriodOnDischargeTime;
    int m_iPeriodOnOtherTime;
    int m_history_data_limit;
    NorthService *m_pNorService;
    bool m_bTimeSync;
};


#endif //BAT_MANAGER_H