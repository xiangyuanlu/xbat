#include "bat_manager.h"
#include <string.h>
#include <fstream>
#ifndef XBAT_X86
#include "../common/xstd/include/xtsdb_api.h"
#endif

BatManager *BatManager::m_pInst = nullptr;
std::mutex BatManager::m_mutex;

BatManager::BatManager() {
    m_pXBatSystem = nullptr;
    m_pXBatEnv = nullptr;
    m_pXBatNorth = nullptr;
    m_iFlashTimeout = 18000;
    m_iPeriodOnDischargeTime = 10;
    m_iPeriodOnOtherTime = 900;
    m_history_data_limit = 100000;
    m_pNorService = nullptr;
    m_eStatus = BAT_IDLE;
    init();
}


//根据数据库初始化Group
void BatManager::init() {
    for (int idx = 0; idx < XBUS_MAX_GROUP_NUM; idx++) {
        m_pGroup[idx] = nullptr;
    }
    if (m_pXBatEnv == nullptr) {
        m_pXBatEnv = new XBatEnv();
    }
    if (m_pXBatSystem == nullptr) {
        m_pXBatSystem = new XBatSystem();
    }
    if (m_pXBatNorth == nullptr) {
        m_pXBatNorth = new XBatNorth();
    }

#ifndef XBAT_X86
    XtsdbInit("/xbrother/app/xbat/config/global/xtsdb.json");
#endif
    m_pXBatEnv->SetFlashTimeout(m_iFlashTimeout);
    std::vector<T_GroupInfo> vctGroupInfo;
    m_dbData = XBatDb::Inst(DB_DATA);
    m_dbConfig = XBatDb::Inst(DB_CONFIG);
    TableGroupInfo *tableGroupInfo = dynamic_cast<TableGroupInfo *>(m_dbConfig->GetTable(TABLE_GroupInfo));
    tableGroupInfo->GetList(vctGroupInfo);
    for (T_GroupInfo &groupInfo : vctGroupInfo) {
        AddGroup(groupInfo.iGroupIndex);
    }
#ifndef XBAT_X86
    threadHandler();
#endif
}

bool BatManager::GetEnvStatus(T_EnvStatus &envStatus) {
    return m_pXBatEnv->GetEnvStatus(envStatus);
}

bool BatManager::GetEnvThreshold(T_ThresholdEnv &thresholdEnv, bool bReadFromDb) {
    return m_pXBatEnv->GetEnvThreshold(thresholdEnv, bReadFromDb);
}

bool BatManager::SetEnvThreshold(T_ThresholdEnv thresholdEnv) {
    return m_pXBatEnv->SetEnvThreshold(thresholdEnv);
}

bool BatManager::GetEnvAlarmList(std::vector<T_AlarmHistory> &vctAlarm) {
    return m_pXBatEnv->GetAlarmList(vctAlarm);
}

bool BatManager::AddGroup(int groupIndex) {
    if (m_pGroup[groupIndex] == nullptr) {
        m_pGroup[groupIndex] = new XBatGroup(groupIndex);
        m_pGroup[groupIndex]->SetFlashTimeout(m_iFlashTimeout, m_iPeriodOnDischargeTime, m_iPeriodOnOtherTime);
    } else {
        Errorf("BatManager AddGroup fail");
        return false;
    }
    return true;
}

bool BatManager::DeleteGroup(int groupIndex) {
    if (m_pGroup[groupIndex] != nullptr) {
        m_pGroup[groupIndex]->delRModInfoFromDb();
        delete m_pGroup[groupIndex];
        m_pGroup[groupIndex] = nullptr;
        Errorf("BatManager DeleteGroup %d OK", groupIndex);
    } else {
        return false;
    }
    return true;
}

XBatGroup *BatManager::GetGroup(int groupIndex) {
    if (groupIndex < 0 || groupIndex >= XBUS_MAX_GROUP_NUM) {
        return nullptr;
    }
    return m_pGroup[groupIndex];
}

int BatManager::GroupCnt() {
    int cnt = 0;
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        if (m_pGroup[i] != nullptr) {
            cnt++;
        }
    }
    return cnt;
}

bool BatManager::GetWhiteList(std::vector<T_WhiteList> &vctWhiteList) {
    return m_pXBatSystem->GetWhiteList(vctWhiteList);
}

bool BatManager::GetWhiteList(std::vector<T_WhiteList> &vctWhiteList, int pageStart, int pageSize, int &iTotal) {
    return m_pXBatSystem->GetWhiteList(vctWhiteList, pageStart, pageSize, iTotal);
}

bool BatManager::SetWhiteList(T_WhiteList tWhiteList) {
    return m_pXBatSystem->SetWhiteList(tWhiteList);
}

bool BatManager::DelWhiteList(T_WhiteList tWhiteList) {
    return m_pXBatSystem->DelWhiteList(tWhiteList);
}

bool BatManager::DelAllWhiteList() {
    return m_pXBatSystem->DelAllWhiteList();
}

bool BatManager::SaveThresholdCsv(const string &path) {
    //update db
    TableThreshold *ptableThreshold = dynamic_cast<TableThreshold *>(m_dbConfig->GetTable(TABLE_Threshold));
    ptableThreshold->SaveCsv(path);
    return true;
}

bool BatManager::LoadThresholdCsv(const string &path) {
    //update db
    TableThreshold *ptableThreshold = dynamic_cast<TableThreshold *>(m_dbConfig->GetTable(TABLE_Threshold));
    //获取可是组号
    std::vector<int> vctGroup;
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        if (m_pGroup[i] != nullptr) {
            vctGroup.push_back(i);
        }
    }
    bool err = ptableThreshold->LoadCsv(path, vctGroup);

    //update cache
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        if (m_pGroup[i] != nullptr) {
            T_Threshold tThreshold;
            m_pGroup[i]->GetThreshold(tThreshold, true);
        }
    }
    return err;
}

bool BatManager::DeleteGroupByPort(int port) {
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        if (m_pGroup[i] != nullptr) {
            if (m_pGroup[i]->ContainPort(port)) {
                DeleteGroup(i);
                //删除组参数文件
                string fileName = "Group_" + to_string(i) + ".xlsx";
                string fpath = SOC_FILE_PATH;
                fpath += "/" + fileName;
                ExecCmdWithoutResult("rm -rf " + fpath);
                continue;
            }
        }
    }
    return true;
}

bool BatManager::SaveAlarmCsv(const string &path, int start_time, int end_time, int groupIndex) {
    TableAlarmHistory *ptableAlarmHis = dynamic_cast<TableAlarmHistory *>(m_dbData->GetTable(TABLE_AlarmHistory));
    ptableAlarmHis->SaveHisAlarmCsv(path, start_time, end_time, groupIndex);
    return true;
}

void BatManager::SetStatus(E_BAT_STATUS batStatus) {
    m_eStatus = batStatus;
}

E_BAT_STATUS BatManager::GetStatus() {
    return m_eStatus;
}

void BatManager::SetFlashTimeout(int timeout, int periodOnDischargeTime, int iPeriodOnOtherTime, int historyDataLimit) {
    m_iFlashTimeout = timeout;
    m_iPeriodOnDischargeTime = periodOnDischargeTime;
    m_iPeriodOnOtherTime = iPeriodOnOtherTime;
    m_history_data_limit = historyDataLimit;
    m_pXBatEnv->SetFlashTimeout(m_iFlashTimeout);
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        if (m_pGroup[i] != nullptr) {
            m_pGroup[i]->SetFlashTimeout(m_iFlashTimeout, m_iPeriodOnDischargeTime, m_iPeriodOnOtherTime);
        }
    }
}

bool BatManager::GetHistoryAlarmList(std::vector<T_AlarmHistory> &vctAlarm, int start_time, int end_time, S_Page &page) {
    TableAlarmHistory *pTableAlarmHistory = dynamic_cast<TableAlarmHistory *>(m_dbData->GetTable(TABLE_AlarmHistory));
    pTableAlarmHistory->GetListByTimeAndGroup(vctAlarm, start_time, end_time, XBUS_MAX_GROUP_NUM, page);
    if (vctAlarm.size() == 0) {
        return false;
    }
    return true;
}

void BatManager::Restore() {
    for (int groupIndex = 0; groupIndex < XBUS_MAX_GROUP_NUM; groupIndex++) {
        if (m_pGroup[groupIndex] != nullptr) {
            delete m_pGroup[groupIndex];
            m_pGroup[groupIndex] = nullptr;
            Errorf("BatManager DeleteGroup %d OK", groupIndex);
        }
    }
    delete m_pXBatEnv;
    m_dbData->DeleteDb();
    m_dbConfig->DeleteDb();
}

/*-----------------------------North Api begin-----------------------------*/
bool BatManager::GetNorthInterface(T_NorthInterface &tNorthInterface) {
    return m_pXBatNorth->GetNorthInterface(tNorthInterface);
}

bool BatManager::SetNorthInterface(T_NorthInterface tNorthInterface) {
    return m_pXBatNorth->SetNorthInterface(tNorthInterface);
}

bool BatManager::GetSnmpConfig(T_Snmp &tSnmp) {
    return m_pXBatNorth->GetSnmpConfig(tSnmp);
}

bool BatManager::SetSnmpConfig(const T_Snmp &tSnmp) {
    return m_pXBatNorth->SetSnmpConfig(tSnmp);
}

bool BatManager::GetModbusTcpConfig(T_ModbusTcp &tModbusTcp) {
    return m_pXBatNorth->GetModbusTcpConfig(tModbusTcp);
}

bool BatManager::SetModbusTcpConfig(const T_ModbusTcp &tModbusTcp) {
    return m_pXBatNorth->SetModbusTcpConfig(tModbusTcp);
}

bool BatManager::GetModbusRtuConfig(T_ModbusRtu &tModbusRtu) {
    return m_pXBatNorth->GetModbusRtuConfig(tModbusRtu);
}

bool BatManager::SetModbusRtuConfig(const T_ModbusRtu &tModbusRtu) {
    return m_pXBatNorth->SetModbusRtuConfig(tModbusRtu);
}
/*-----------------------------North Api end-----------------------------*/

/*-----------------------------HistoryData Api Start----------------------*/
bool BatManager::GetGroupHistoryList(string &dataStr, int start_time, int end_time, vector<string> &groups, int type, int &data_cnt, int &total) {
#ifndef XBAT_X86
    TWebParam tWebParam;
    tWebParam.iTsStart = start_time;
    tWebParam.iTsEnd = end_time;
    for (auto &str: groups) {
        int group = DecStringToInt(str) + 1;
        string spotId = to_string(group) + "_" + to_string(type+1) + "_0";
        tWebParam.spotIdList.push_back(spotId);
    }
    int data_limit = 100000;
    data_cnt = 0;
    total = 0;
    std::map<std::string,std::vector<TDataUnit>> dataMap;
    XtsdbGetData(tWebParam, dataMap);//获取数据

    for (auto &spotId : tWebParam.spotIdList) {
        auto mapIter = dataMap.find(spotId);
        if (mapIter == dataMap.end()) {
            continue;
        }
        int vctSize = mapIter->second.size();
        if (vctSize == 0) {
            continue;
        }
        total += vctSize;
        if (data_cnt >= data_limit) {
            continue;
        }
        size_t pos = mapIter->first.find("_");
        string str_group = mapIter->first.substr(0, pos);
        int group = DecStringToInt(str_group);
        str_group = to_string(group-1);

        std::vector<TDataUnit> &dataVct = mapIter->second;
        for (int i = 0; i < vctSize; i++) {
            if (data_cnt >= data_limit) {
                break;
            }
            data_cnt++;
            if (!StringEndWith(dataStr, "[")) {
                dataStr += ",";
            }
            dataStr += "\"";

            dataStr += str_group;
            dataStr += "|";

            dataVct[i].val_.floatVal = dataVct[i].val_.floatVal <= ERROR_DATA_VALUE ? 0 : dataVct[i].val_.floatVal;
            char temC[10] = {0};
            if (type == 0) {
                sprintf(temC, "%.3f", dataVct[i].val_.floatVal);
            } else {
                sprintf(temC, "%.2f", dataVct[i].val_.floatVal);
            }

            dataStr += temC;//to_string(dataVct[i].val_.floatVal);
            dataStr += "|";

            dataStr += to_string(dataVct[i].iTstamp);
            dataStr += "\"";
        }
        dataMap.erase(mapIter);
    }
#endif

    return true;
}

bool BatManager::ExportGroupHistory(map<unsigned int, vector<T_GroupHistoryData>> &mHistory, int start_time, int end_time, vector<string> &groups, int type) {
#ifndef XBAT_X86
    TWebParam tWebParam;
    tWebParam.iTsStart = start_time;
    tWebParam.iTsEnd = end_time;
    for (auto &str: groups) {
        int group = DecStringToInt(str) + 1;
        string spotId = to_string(group) + "_" + to_string(type+1) + "_0";
        tWebParam.spotIdList.push_back(spotId);
    }

    std::map<std::string,std::vector<TDataUnit>> dataMap;
    XtsdbGetData(tWebParam, dataMap);//获取数据
    for (auto &mapIter : dataMap) {
        int vctSize = mapIter.second.size();
        if (vctSize == 0) {
            continue;
        }
        size_t pos = mapIter.first.find("_");
        string str_group = mapIter.first.substr(0, pos);
        int group = DecStringToInt(str_group)-1;

        std::vector<TDataUnit> &dataVct = mapIter.second;
        for (int i = 0; i < dataVct.size(); i++) {
            int iTime = dataVct[i].iTstamp;
            T_GroupHistoryData gData;
            gData.group = group;
            gData.value = dataVct[i].val_.floatVal <= ERROR_DATA_VALUE ? 0 : dataVct[i].val_.floatVal;
            mHistory[iTime].push_back(gData);
        }
    }
#endif
    return true;
}

bool BatManager::GetBatHistoryList(string &dataStr, int start_time, int end_time, vector<string> &bats, int type, int &data_cnt, int &total) {
#ifndef XBAT_X86
    E_RESOURCE_BAT_TYPE batType;
    switch (type) {
        case 2://电压
            batType = Res_Single_BAT_V;
            break;
        case 3://内阻
            batType = Res_Single_BAT_R;
            break;
        case 4://温度
            batType = Res_Single_BAT_T;
            break;
        default:
            return true;
    }
    TWebParam tWebParam;
    tWebParam.iTsStart = start_time;
    tWebParam.iTsEnd = end_time;
    string patternBat = "_";
    for (auto &strs: bats) {
        size_t offset = strs.find(patternBat);
        int iGroup = DecStringToInt(strs.substr(0, offset));
        int iBatIndex = DecStringToInt(strs.substr(offset + patternBat.size()));

        string spotId = to_string(iGroup+1) + "_" + to_string(batType) + "_" + to_string(iBatIndex);
        tWebParam.spotIdList.push_back(spotId);
    }

    int data_limit = 100000;
    data_cnt = 0;
    total = 0;
    std::map<std::string,std::vector<TDataUnit>> dataMap;
    XtsdbGetData(tWebParam, dataMap);//获取数据
    for (auto &spotId : tWebParam.spotIdList) {
        auto mapIter = dataMap.find(spotId);
        if (mapIter == dataMap.end()) {
            continue;
        }
        int vctSize = mapIter->second.size();
        if (vctSize == 0) {
            continue;
        }
        total += vctSize;
        if (data_cnt >= data_limit) {
            continue;
        }

        size_t pos = spotId.find("_");
        int group = DecStringToInt(spotId.substr(0, pos))-1;
        pos = spotId.rfind("_");
        int batIndex = DecStringToInt(spotId.substr(pos+1));

        char tempChar[20];
        string iStr = "";
        memset(tempChar, 0, 20);
        sprintf(tempChar, "\"%d|%d|", group, batIndex);
        iStr += tempChar;

        std::vector<TDataUnit> &dataVct = mapIter->second;
        for (int i = 0; i < vctSize; i++) {
            if (data_cnt >= data_limit) {
                break;
            }
            data_cnt++;
            if (!StringEndWith(dataStr, "[")) {
                dataStr += ",";
            }

            dataStr += iStr;
            float fVal = dataVct[i].val_.floatVal;
            memset(tempChar, 0, 20);
            switch (type) {
                case 2://电压
                    sprintf(tempChar, "%.3f|%d\"", fVal > ERROR_DATA_VALUE ? fVal : 0, dataVct[i].iTstamp);
                    break;
                case 3://内阻
                    sprintf(tempChar, "%.2f|%d\"", fVal > ERROR_DATA_VALUE ? fVal : 0, dataVct[i].iTstamp);
                    break;
                case 4://温度
                    sprintf(tempChar, "%.1f|%d\"", fVal > ERROR_DATA_VALUE ? fVal : 0, dataVct[i].iTstamp);
                    break;
                default:
                    break;
            }
            dataStr += tempChar;
        }
        dataMap.erase(mapIter);
    }
#endif
    return true;
}

bool BatManager::ExportBatHistory(map<unsigned int, vector<T_BatHistoryData>> &mHistory, int start_time, int end_time, vector<string> &bats, int type) {
#ifndef XBAT_X86
    E_RESOURCE_BAT_TYPE batType;
    switch (type) {
        case 2://电压
            batType = Res_Single_BAT_V;
            break;
        case 3://内阻
            batType = Res_Single_BAT_R;
            break;
        case 4://温度
            batType = Res_Single_BAT_T;
            break;
        default:
            return true;
    }

    TWebParam tWebParam;
    tWebParam.iTsStart = start_time;
    tWebParam.iTsEnd = end_time;
    string patternBat = "_";
    for (auto &strs: bats) {
        size_t offset = strs.find(patternBat);
        int iGroup = DecStringToInt(strs.substr(0, offset));
        int iBatIndex = DecStringToInt(strs.substr(offset + patternBat.size()));

        string spotId = to_string(iGroup+1) + "_" + to_string(batType) + "_" + to_string(iBatIndex);
        tWebParam.spotIdList.push_back(spotId);
    }

    std::map<std::string,std::vector<TDataUnit>> dataMap;
    XtsdbGetData(tWebParam, dataMap);//获取数据
    for (auto &mapIter : dataMap) {
        int vctSize = mapIter.second.size();
        if (vctSize == 0) {
            continue;
        }

        string spotId = mapIter.first;
        size_t pos = spotId.find("_");
        int group = DecStringToInt(spotId.substr(0, pos))-1;
        pos = spotId.rfind("_");
        int batIndex = DecStringToInt(spotId.substr(pos+1));

        T_BatHistoryData bData;
        bData.group = group;
        bData.batIndex = batIndex;
        std::vector<TDataUnit> &dataVct = mapIter.second;
        for (int i = 0; i < vctSize; i++) {
            int iTime =  dataVct[i].iTstamp;
            bData.value = dataVct[i].val_.floatVal;
            mHistory[iTime].push_back(bData);
        }
    }
#endif
    return true;
}

/*-----------------------------HistoryData Api End-----------------------*/

/*----------------------------Modbus XBM Data Poit Api------------------------*/
bool BatManager::GetWorkingStatus() {
    bool b_working = true;
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        if (m_pGroup[i] != nullptr && !m_pGroup[i]->GetWorkingStatus()) {
            b_working = false;
            break;
        }
    }
    if (b_working) {
        updateNorth(Res_XBM_TesterFault, 0);
        updateNorth(Res_XBM_Communication, 0);
    } else {
        updateNorth(Res_XBM_TesterFault, 1);
        updateNorth(Res_XBM_Communication, 1);
    }

    std::vector<T_AlarmHistory> vctAlarm;
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        do{
            if (m_pGroup[i] == nullptr) {
                break;
            }
            m_pGroup[i]->GetAlarmList(vctAlarm);
            for (T_AlarmHistory &alarm : vctAlarm) {
                if (alarm.iRestoreTime <= 0) {
                    updateNorth(Res_XBM_Alarm, 1);
                    return b_working;
                }
            }
            vctAlarm.clear();
        } while (false);

    }

    //查询环境告警
    vctAlarm.clear();
    GetEnvAlarmList(vctAlarm);
    for (T_AlarmHistory &alarm : vctAlarm) {
        if (alarm.iRestoreTime <= 0) {
            updateNorth(Res_XBM_Alarm, 1);
            return b_working;
        }
    }

    updateNorth(Res_XBM_Alarm, 0);
    return b_working;
}

void BatManager::GetXbatCapacity() {
    float capacity = -9999;
    for (int groupIndex = 0; groupIndex < XBUS_MAX_GROUP_NUM; groupIndex++) {
        if (m_pGroup[groupIndex] != nullptr) {
            T_GroupStatus groupStatus;
            m_pGroup[groupIndex]->GetGroupStatus(groupStatus);

            if (groupStatus.iRemainVolume < 0) {
                continue;
            }
            if (capacity < 0 || capacity > groupStatus.iRemainVolume ) {
                capacity = groupStatus.iRemainVolume;
            }
        }
    }
    updateNorth(Res_XBM_Capacity, capacity);
}

void BatManager::GetRemainingTime() {
    int iTime = -9999;
    for (int groupIndex = 0; groupIndex < XBUS_MAX_GROUP_NUM; groupIndex++) {
        if (m_pGroup[groupIndex] != nullptr) {
            T_GroupStatus groupStatus;
            m_pGroup[groupIndex]->GetGroupStatus(groupStatus);
            if (groupStatus.eChargeStatus != BAT_STATUS_DISCHARGE) {
                continue;
            }
            if (groupStatus.iRemainTime < 0) {
                continue;
            }
            if (iTime < 0 || iTime > groupStatus.iRemainTime) {
                iTime = groupStatus.iRemainTime;
            }
        }
    }
    updateNorth(Res_XBM_RemainingTime, iTime);
}

string BatManager::getResourceId(E_RESOURCE_XBM_TYPE batType) {
    return "0_0_" + to_string(batType);
}

void BatManager::updateNorth(E_RESOURCE_XBM_TYPE batType, float value) {
    string resource_id = getResourceId(batType);
    char buf[20];
    memset(buf, 0, sizeof(char) * 20);
    if (batType == Res_XBM_Capacity) {
        sprintf(buf, "%.1f", value);
    } else {
        sprintf(buf, "%d", (int)value);
    }
    string buf_s = buf;
    if (m_pNorService == nullptr) {
        m_pNorService = NorthService::Inst();
    }
    m_pNorService->UpdateValue(resource_id, buf_s);
}
/*----------------------------Modbus XBM Data Poit Api End-----------------------*/

void BatManager::threadHandler() {
    int iCount = 0;
    auto tHandler = [&]() {
        while (true) {
            updateAlarmState();
            iCount++;
            if (iCount >= 900) {
                iCount = 0;
                TimeSync();
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    };
    std::thread th(tHandler);
    th.detach();
}

//SET继电器常开触点状态
void BatManager::updateAlarmState() {
    //查询所有组
    for (int i = 0; i < XBUS_MAX_GROUP_NUM; i++) {
        XBatGroup *pGroup = m_pInst->GetGroup(i);
        if (pGroup != nullptr) {
            std::vector <T_AlarmHistory> vctAlarm;
            pGroup->GetAlarmList(vctAlarm);
            for (T_AlarmHistory &alarm : vctAlarm) {
                if (alarm.iRestoreTime == 0) {
                    m_pXBatEnv->SetAlarmState(true);
                    return;
                }
            }
        }
    }

    //查询环境告警
    std::vector <T_AlarmHistory> vctAlarm;
    m_pXBatEnv->GetAlarmList(vctAlarm);
    for (T_AlarmHistory &alarm : vctAlarm) {
        if (alarm.iRestoreTime == 0) {
            m_pXBatEnv->SetAlarmState(true);
            return;
        }
    }
    m_pXBatEnv->SetAlarmState(false);
}

//时间同步接口
void BatManager::TimeSync() {
    if (!CanAccess("/xbrother/app/xbat/script/sync_time.sh")) {
        return;
    }
    string timeServer = "";
    string autoUpdate = "";

    std::ifstream fileS;
    fileS.open("/xbrother/app/xbat/script/sync_time.sh");      // open input file
    if(fileS.is_open()==false) {
        return;
    }
    fileS.seekg(0, std::ios::end);
    int length = fileS.tellg();
    fileS.seekg(0, std::ios::beg);
    char *buffer = new char[length+1];
    memset(buffer, 0, length+1);
    fileS.read(buffer, length);
    fileS.close();

    vector<string> tempV =  SplitString(buffer, "\n");
    delete []buffer;
    for (auto &s : tempV) {
        if (s.find("NTP_SERVER=") != string::npos) {
            timeServer = s.substr(s.find("=")+1);
        }
        if (s.find("AUTO_UPDATE=") != string::npos) {
            autoUpdate = s.substr(s.find("=")+1);
        }
    }
    if (timeServer.size() == 0 || autoUpdate.size() == 0 || autoUpdate == "0") {
        return;
    }

    string strCmd = "/usr/bin/ntpdate -b "+ timeServer+" && hwclock -uw";
    ExecCmdWithoutResult(strCmd);
}

