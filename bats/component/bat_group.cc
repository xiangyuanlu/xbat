#include "bat_group.h"
#include "../xbus/xbus_port.h"
#include "../../common/json/CJsonObject.h"
#include <cmath>
#include <thread>
#include <unistd.h>
#include <stdlib.h>
#include "../bat_manager.h"
#ifdef TSDB
#include "../../common/xstd/include/xtsdb_api.h"
#endif

XBatGroup::XBatGroup(int grpIdx) {
    if (grpIdx >= XBUS_MAX_GROUP_NUM) {
        return;
    }
    m_iGroupIndex = grpIdx;
    m_dbConfig = XBatDb::Inst(DB_CONFIG);
    m_dbData = XBatDb::Inst(DB_DATA);
    m_tGrp.iGroupIndex = grpIdx;

    m_iFlashTimeout = 18000;
    m_iPeriodOnDischargeTime = 10;
    m_iPeriodOnOtherTime = 900;
    m_eStatus = R_TEST_IDLE;
    m_socParam = nullptr;
    m_bCaliStop = false;
    init();
}

XBatGroup::~XBatGroup() {
    while (!m_MeasureThread.bFinishFlag || !m_HistoryThread.bFinishFlag || !m_AlarmThread.bFinishFlag) {
        m_MeasureThread.bRun = false;
        m_HistoryThread.bRun = false;
        m_AlarmThread.bRun = false;
        msleep(1000);
    }

    //删除Modbus对应组信息
    auto deleteHandler = [&]() {
        NorthService::Inst()->DeleteGroup(m_iGroupIndex);
    };
    std::thread deleteThread(deleteHandler);
    deleteThread.detach();

    m_pTableGroupInfo->Delete(m_iGroupIndex);
    m_pTableGroupParam->Delete(m_iGroupIndex);
    m_pTableThreshold->Delete(m_iGroupIndex);
    if (m_socParam != nullptr) {
        delete m_socParam;
    }
    updateNorth( Res_Group_R_Count, 0, 0);
    //将内阻状态清零
    for (auto &iter : m_tGrp.mapPortR) {
        int portIndex = iter.first;
        XBusPort::Inst(portIndex)->ResetRInfoListByGroup(m_iGroupIndex);
    }
    //将电流模块状态清零
    int sensorAddr = m_tGrp.tGroupInfo.iI_Index;
    int sensorPort = m_tGrp.tGroupInfo.iIPortIndex;
    for (int i = 0; i < 4; i++) {
        int tIndex = (sensorAddr >> (i * 4)) & 0x0F;
        if (tIndex != 0) {
            int tPort = (sensorPort >> (i * 4)) & 0x0F;
            float fI = ERROR_DATA_VALUE;
            XBusPort* pXbus = XBusPort::Inst(tPort);
            if (pXbus != nullptr) {
                pXbus->SetIStatus(tIndex, 255, SENSOR_FREE);
            }
        }
    }
    //清除告警信息
    m_tGrp.mapAlarmList.clear();
    m_pTableAlarming->Delete(m_iGroupIndex);
}

void XBatGroup::init() {
    m_pNorService = NorthService::Inst();
    m_pTableThreshold = dynamic_cast<TableThreshold *>(m_dbConfig->GetTable(TABLE_Threshold));
    m_pTableGroupParam = dynamic_cast<TableGroupParam *>(m_dbConfig->GetTable(TABLE_GroupParam));
    m_pTableGroupInfo = dynamic_cast<TableGroupInfo *>(m_dbConfig->GetTable(TABLE_GroupInfo));
    m_pTableRModInfo = dynamic_cast<TableRModInfo *>(m_dbConfig->GetTable(TABLE_RModInfo));
    m_pTableAlarmHistory = dynamic_cast<TableAlarmHistory *>(m_dbData->GetTable(TABLE_AlarmHistory));
    m_pTableAlarming = dynamic_cast<TableAlarmingInfo *>(m_dbData->GetTable(TABLE_Alarming));

    m_tGrp.tGroupParam.iGroupIndex = m_tGrp.iGroupIndex;
    m_tGrp.tGroupInfo.iGroupIndex = m_tGrp.iGroupIndex;
    m_tGrp.tThreshold.iGroupIndex = m_tGrp.iGroupIndex;
    m_tGrp.tGroupStatus.iGroupIndex = m_tGrp.iGroupIndex;
    m_tGrp.tGroupStatus.iRemainVolume = ERROR_DATA_VALUE;
    m_tGrp.tGroupStatus.iRemainTime = ERROR_DATA_VALUE;
    m_tGrp.tGroupStatus.eChargeStatus = BAT_STATUS_CHARGE_FC;
    m_tGrp.tGroupStatus.fI = ERROR_DATA_VALUE;
    m_tGrp.tGroupStatus.fV = ERROR_DATA_VALUE;
    m_tGrp.tGroupInfo.iIPortIndex = 0;
    m_tGrp.tGroupInfo.iI_Index = 0;
    m_tGrp.tGroupInfo.iVPortIndex = 0;
    m_tGrp.tGroupInfo.iV_Index = 0;

    m_TimeCount = GetSystemTimeCount();
    //获取基本信息
    m_pTableGroupInfo->GetOne(m_tGrp.tGroupInfo);
    //获取采集参数
    m_pTableGroupParam->GetOne(m_tGrp.tGroupParam);
    //获取阈值信息
    m_tGrp.tThreshold.fVGroupMax = ERROR_DATA_VALUE;
    m_pTableThreshold->GetOne(m_tGrp.tThreshold);
    //回读实时告警数据
    vector<T_AlarmHistory> vctAlarm;
    m_pTableAlarming->GetAlarmListByGroup( vctAlarm, m_iGroupIndex);
    for (auto &alarm : vctAlarm) {
        int key = getAlarmKey(alarm.iPortIndex, alarm.iSensorType, alarm.iSensorIndex, alarm.iAlarmType);
        T_AlarmCache alarmCache;
        alarmCache.fAlarmValue = alarm.fAlarmValue;
        alarmCache.iAlarmTime = alarm.iAlarmTime;
        alarmCache.iRestoreTime = 0;
        m_tGrp.mapAlarmList[key].push_back(alarmCache);
    }
    //初始化组下的端口内阻列表信息
    m_tGrp.tGroupInfo.iRCnt = 0;
    for (int portIndex = 0; portIndex < XBUS_MAX_COM_NUM; portIndex++) {
        T_PortR portR;
        if (XBusPort::Inst(portIndex)->GetRInfoListByGroup(m_iGroupIndex, portR.vctRInfo)) {
            portR.iRCount = portR.vctRInfo.size();
            portR.iRStart = portR.vctRInfo[0].iRIndex;
            m_tGrp.mapPortR[portIndex] = portR;
        }
    }
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        portR.iRCount = portR.vctRInfo.size();
        if (portR.iRCount > 0) {
            portR.iRStart = portR.vctRInfo[0].iRIndex;
        }
        for (T_RInfo &rInfo : portR.vctRInfo) {
            T_RStatus rStatus;
            rStatus.iIndex = rInfo.iRIndex;
            rStatus.fV = ERROR_DATA_VALUE;
            rStatus.fT = ERROR_DATA_VALUE;
            rStatus.fR = ERROR_DATA_VALUE;
            rStatus.fVEquilibrium = ERROR_DATA_VALUE;
            rStatus.fREquilibrium = ERROR_DATA_VALUE;
            rStatus.fRChangeRate = ERROR_DATA_VALUE;
            rStatus.iUpdatedTime = 0;
            rStatus.iRLatestTime = 0;
            rStatus.alarmStatus = -1;
            rStatus.ligthStatus = -1;
            portR.vctRStatus.push_back(rStatus);
        }
        m_tGrp.tGroupInfo.iRCnt += portR.iRCount;
    }
    //初始化组的电流模块信息
    //m_tGrp.tGroupInfo.iIPortIndex = 0xff;
    //m_tGrp.tGroupInfo.iI_Index = 0;
    m_tGrp.tGroupInfo.iICnt = 0;
    for (int portIndex = 0; portIndex < XBUS_MAX_COM_NUM; portIndex++) {
        std::vector <T_IInfo> vctIInfo;
        XBusPort::Inst(portIndex)->GetIInfoListByGroup(m_iGroupIndex, vctIInfo);
        if (vctIInfo.size() > 0) {
            m_tGrp.tGroupInfo.iICnt += vctIInfo.size();
            break;
        }
    }
    //启动采集线程
    m_MeasureThread.set(true, false, false, false);
    std::thread tDataMeasure(&XBatGroup::MeasureThreadProcess, this);
    tDataMeasure.detach();

    m_AlarmThread.set(true, false, false, false);
    std::thread tAlarmProcess(&XBatGroup::AlarmThreadProcess, this);
    tAlarmProcess.detach();

#ifdef TSDB
    m_HistoryThread.set(true, false, false, false);
    std::thread tHistoryMeasure(&XBatGroup::HistoryDataThreadProcess, this);
    tHistoryMeasure.detach();
#endif

}

/*--------------------------------电池组信息，Get / Set / Delete-----------------------------------*/
bool XBatGroup::GetGroupInfo(T_GroupInfo &groupInfo) {
    m_tGrp.tGroupInfo.iCombineType = GetPortCombineType();
    groupInfo = m_tGrp.tGroupInfo;
    return true;
}

bool XBatGroup::SetGroupInfo(const T_GroupInfo &groupInfo) {
    SetIInfo(groupInfo.iIPortIndex, groupInfo.iI_Index);
    m_tGrp.tGroupInfo = groupInfo;
    m_tGrp.tGroupInfo.iCombineType = GetPortCombineType();
    m_pTableGroupInfo->Set(groupInfo);

    if (m_socParam != nullptr) {
        delete m_socParam;
        m_socParam = nullptr;
    }
    //重启一次历史数据线程，重新计算放电容量和时间
    if (m_HistoryThread.bRun) {
        m_HistoryThread.bRun = false;
        while (!m_HistoryThread.bFinishFlag) {
            msleep(1000);
        }
        m_HistoryThread.set(true, false, false, false);
        std::thread tHistoryMeasure(&XBatGroup::HistoryDataThreadProcess, this);
        tHistoryMeasure.detach();
    }
    return true;
}

/*--------------------------------电池组 端口号集合、电阻模块数、电流模块数，Get-----------------------------------*/
void XBatGroup::SetChargeStatus() {
    if (m_tGrp.tGroupStatus.fI <= ERROR_DATA_VALUE) {
        m_tGrp.tGroupStatus.eChargeStatus = BAT_STATUS_CHARGE_FC;
        return;
    }
    if (m_tGrp.tGroupStatus.fI < (-1 * m_tGrp.tGroupParam.fIChargeCondition)) {
        m_tGrp.tGroupStatus.eChargeStatus = BAT_STATUS_DISCHARGE;
    } else if (fabs(m_tGrp.tGroupStatus.fI) <= m_tGrp.tGroupParam.fIChargeCondition) {
        m_tGrp.tGroupStatus.eChargeStatus = BAT_STATUS_CHARGE_FC;
    } else {
        m_tGrp.tGroupStatus.eChargeStatus = BAT_STATUS_CHARGE_JC;
    }
}

E_CHARGE_STATUS XBatGroup::GetChargeStatus() {
    return m_tGrp.tGroupStatus.eChargeStatus;
}

/*--------------------------------电池组状态，Get-----------------------------------*/
bool XBatGroup::GetGroupStatus(T_GroupStatus &grpStatus) {
    grpStatus = m_tGrp.tGroupStatus;
    return true;
}

bool XBatGroup::GetRStatusList(std::vector <T_RStatus> &vctRStatus, S_Page &page, int &total) {
    int i = 0, start = 0;
    start = (page.number - 1) * page.size;
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        total += portR.vctRStatus.size();
        for (T_RStatus &tRStatus : portR.vctRStatus) {
            i++;
            if (i > start) {
                if (vctRStatus.size() >= page.size) {
                    break;
                }
                vctRStatus.push_back(tRStatus);
            }
        }
    }
    return true;
}

bool XBatGroup::GetRStatusByBatIndex(int portIndex, int batIndex, T_RStatus &rStatus) {
    int i = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        if (iter.first != portIndex) {
            continue;
        }
        T_PortR &portR = iter.second;
        for (T_RStatus &tRStatus : portR.vctRStatus) {
            i++;
            if (batIndex == i) {
                rStatus = tRStatus;
                return true;
            }
        }
    }
    return false;
}

bool XBatGroup::GetRStatusByBatIndex(int batIndex, T_RStatus &rStatus) {
    int count = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        for (T_RStatus &tRStatus : portR.vctRStatus) {
            count++;
            if (count == batIndex) {
                rStatus = tRStatus;
                return true;
            }
        }
    }
    return false;
}

/*--------------------------------获取告警列表-----------------------------------------------*/
bool XBatGroup::GetAlarmList(std::vector <T_AlarmHistory> &vctAlarm) {
    //实时告警从内存取
    for (auto &iter : m_tGrp.mapAlarmList) {
        std::vector <T_AlarmCache> &alarms = iter.second;
        T_AlarmHistory alarm;
        parseAlarmKey(iter.first, alarm.iGroupIndex, alarm.iPortIndex, alarm.iSensorType, alarm.iSensorIndex, alarm.iAlarmType);
        for (T_AlarmCache &alarmCache : alarms) {
            alarm.fAlarmValue = alarmCache.fAlarmValue;
            alarm.iAlarmTime = alarmCache.iAlarmTime;
            alarm.iRestoreTime = alarmCache.iRestoreTime;

            vctAlarm.push_back(alarm);
        }
    }
    return true;
}

bool XBatGroup::GetHistoryAlarmList(std::vector <T_AlarmHistory> &vctAlarm, int start_time, int end_time, int groupIndex, S_Page &page) {
    m_pTableAlarmHistory->GetListByTimeAndGroup(vctAlarm, start_time, end_time, groupIndex, page);
    if (vctAlarm.size() == 0) {
        return false;
    }
    return true;
}

bool XBatGroup::DelAlarmList(int grpIndex) {
    //实时告警从内存取
    for (auto &iter : m_tGrp.mapAlarmList) {
//      std::vector <T_AlarmCache> &alarms = iter.second;
        T_AlarmHistory alarm;
        parseAlarmKey(iter.first, alarm.iGroupIndex, alarm.iPortIndex, alarm.iSensorType, alarm.iSensorIndex,
                      alarm.iAlarmType);
        if (alarm.iGroupIndex == grpIndex) {
            m_tGrp.mapAlarmList.erase(iter.first);
        }
    }
    return true;
}

/*--------------------------------电池组
 * 阈值，Set-----------------------------------*/
bool XBatGroup::GetThreshold(T_Threshold &threshold, bool bReadFromDb) {
    if (bReadFromDb) {
        auto err = m_pTableThreshold->GetOne(m_tGrp.tThreshold);
        if (err != true) {
            return err;
        }
    }
    threshold = m_tGrp.tThreshold;
    return true;
}

bool XBatGroup::SetThreshold(const T_Threshold &threshold) {
    m_tGrp.tThreshold = threshold;
    m_pTableThreshold->Set(threshold);
    return true;
}

/*--------------------------------电池组管理下的端口信息-----------------------------------*/
int XBatGroup::GetPortCombineType() {
    int combineType = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        combineType |= 0x01 << iter.first;
    }
    return combineType;
}

bool XBatGroup::SetRInfoList(int portIndex, int R_start, int R_size) {
    if (portIndex < 0 || portIndex >= XBUS_MAX_COM_NUM) {
        return false;
    }
    if (ContainPort(portIndex)) {
        m_tGrp.tGroupInfo.iRCnt -= m_tGrp.mapPortR[portIndex].iRCount;
        XBusPort::Inst(portIndex)->SetRInfoList(m_iGroupIndex, m_tGrp.mapPortR[portIndex].iRStart, m_tGrp.mapPortR[portIndex].iRCount, SENSOR_FREE);
    }
    //先修改数据库
    if (XBusPort::Inst(portIndex)->SetRInfoList(m_iGroupIndex, R_start, R_size, SENSOR_USED) != true) {
        Errorf("group:%d, SetRInfoList fail", m_iGroupIndex);
        return false;
    }
    if (R_size == 0) {
        map<int, T_PortR>::iterator iter = m_tGrp.mapPortR.find(portIndex);
        if (iter != m_tGrp.mapPortR.end()) {
            iter->second.vctRInfo.clear();
            iter->second.vctRStatus.clear();
            m_tGrp.mapPortR.erase(iter);
        }
        return true;
    }
    T_PortR &portR = m_tGrp.mapPortR[portIndex];
    portR.iRStart = R_start;
    portR.iRCount = R_size;
    portR.vctRInfo.clear();
    portR.vctRStatus.clear();
    //再从数据库中取，与数据库保持一致
    if (!XBusPort::Inst(portIndex)->GetRInfoListByGroup(m_iGroupIndex, portR.vctRInfo)) {
        Errorf("group:%d, read R info fail", m_iGroupIndex);
        return false;
    }
    //生成R status列表
    for (T_RInfo &rInfo : portR.vctRInfo) {
        T_RStatus rStatus;
        rStatus.iIndex = rInfo.iRIndex;
        rStatus.fV = ERROR_DATA_VALUE;
        rStatus.fT = ERROR_DATA_VALUE;
        rStatus.fR = ERROR_DATA_VALUE;
        rStatus.fVEquilibrium = ERROR_DATA_VALUE;
        rStatus.fREquilibrium = ERROR_DATA_VALUE;
        rStatus.fRChangeRate = ERROR_DATA_VALUE;
        rStatus.iUpdatedTime = 0;
        rStatus.iRLatestTime = 0;
        rStatus.alarmStatus = -1;
        rStatus.ligthStatus = -1;
        portR.vctRStatus.push_back(rStatus);
    }
    m_tGrp.tGroupInfo.iRCnt += portR.vctRInfo.size();
    return true;
}

bool XBatGroup::GetRInfoStartAndSize(int portIndex, int &start, int &size) {
    if (ContainPort(portIndex)) {
        start = m_tGrp.mapPortR[portIndex].iRStart;
        size = m_tGrp.mapPortR[portIndex].iRCount;
        return true;
    }
    return false;
}

bool XBatGroup::GetRInfoList(int portIndex, std::vector <T_RInfo> &vctRInfo) {
    if (m_tGrp.mapPortR.find(portIndex) == m_tGrp.mapPortR.end()) {
        return false;
    }
    T_PortR &portR = m_tGrp.mapPortR[portIndex];
    if (portR.vctRInfo.size() == 0) {
        return false;
    }
    vctRInfo = portR.vctRInfo;
    return true;
}

bool XBatGroup::GetIInfoList(int portIndex, std::vector <T_IInfo> &vctIInfo) {
    if (portIndex < 0 || portIndex >= XBUS_MAX_COM_NUM) {
        return false;
    }
    return XBusPort::Inst(portIndex)->GetIInfoList(vctIInfo);
}

bool XBatGroup::SetIInfo(int portIndex, int iIndex) {
    //先检查该组是否存在电流模块，有则清掉原信息

    int iI_Index = m_tGrp.tGroupInfo.iI_Index;
    int iPortIndex = m_tGrp.tGroupInfo.iIPortIndex;
    for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
        int tmpIindex = (iI_Index >> (i * 4)) & 0x0F;
        if (tmpIindex != 0) {
            int tmpPindex = (iPortIndex >> (i * 4)) & 0x0F;
            if (tmpPindex < 0 || tmpPindex >= XBUS_MAX_COM_NUM)
            {
                cout<<"tmpPindex error.iPortIndex="<<iPortIndex<<" iI_Index="<<iI_Index<<endl;
                continue;
            }
            XBusPort::Inst(tmpPindex)->SetIStatus(tmpIindex, 255, SENSOR_FREE);
        }
    }

    //设置新的电流模块信息
    m_tGrp.tGroupInfo.iI_Index = iIndex;
    m_tGrp.tGroupInfo.iIPortIndex = portIndex;
    m_tGrp.tGroupStatus.fI = ERROR_DATA_VALUE;
    m_tGrp.tGroupStatus.fV = ERROR_DATA_VALUE;
    for (int i = 0; i < XBUS_MAX_COM_NUM; i++) {
        int tmpIindex = (iIndex >> (i * 4)) & 0x0F;
        if (tmpIindex != 0) {
            int tmpPindex = (portIndex >> (i * 4)) & 0x0F;
            if (tmpPindex < 0 || tmpPindex >= XBUS_MAX_COM_NUM)
            {
                cout<<"tmpPindex error.portIndex="<<portIndex<<" iIndex="<<iIndex<<endl;
                continue;
            }
            XBusPort::Inst(tmpPindex)->SetIStatus(tmpIindex, m_iGroupIndex, SENSOR_USED);
        }
    }
    return true;
}

void XBatGroup::GetRICnt(int &R_cnt, int &I_cnt) {
    R_cnt = m_tGrp.tGroupInfo.iRCnt;
    I_cnt = m_tGrp.tGroupInfo.iICnt;
    return;
}

int XBatGroup::GetRCntByPort(int portIndex) {
    if (ContainPort(portIndex)) {
        return m_tGrp.mapPortR[portIndex].iRCount;
    }
    return 0;
}

void XBatGroup::GetPortList(std::vector<int> &vctPort) {
    for (auto &iter : m_tGrp.mapPortR) {
        vctPort.push_back(iter.first);
    }
}

bool XBatGroup::ContainPort(int portIndex) {
    if (m_tGrp.mapPortR.find(portIndex) != m_tGrp.mapPortR.end()) {
        return true;
    }
    return false;
}

//组删除端口时，将R数据库下跟该组相关的重置，只重置内阻模块，不重置电流模块
void XBatGroup::deletePort(int portIdx) {
    if (portIdx < 0 || portIdx >= XBUS_MAX_COM_NUM) {
        return;
    }
    MeasureThreadPause();
    XBusPort::Inst(portIdx)->ResetRInfoListByGroup(m_iGroupIndex);
    MeasureThreadRestart();
    return;
}

//获取组下对应端口号及模块类型的模块地址
bool XBatGroup::GetRIndexList(int port, std::vector<int> &vctR) {
    std::map<int, T_PortR>::iterator iter = m_tGrp.mapPortR.find(port);
    if (iter != m_tGrp.mapPortR.end()) {
        for (auto &v : iter->second.vctRInfo) {
            if (v.iGroupIndex == m_iGroupIndex) {
                vctR.push_back(v.iRIndex);
            }
        }
    }
    return true;
}

//获取组下对应端口号及模块类型的模块地址
bool XBatGroup::GetIIndexList(int port, std::vector<int> &vctI) {
    int iI_Index = m_tGrp.tGroupInfo.iI_Index;
    int iPort = m_tGrp.tGroupInfo.iIPortIndex;
    if ((iI_Index & 0xf0) != 0) {
        for (int i = 0; i < 4; i++) {
            int tmpIndex = (iI_Index >> (i * 4)) & 0x0F;
            int tmpPort = (iPort >> (i * 4)) & 0x0F;
            if (tmpIndex != 0 && tmpPort == port) {
                vctI.push_back(tmpIndex);
            }
        }
    } else if (m_tGrp.tGroupInfo.iI_Index != 0) {
        vctI.push_back(m_tGrp.tGroupInfo.iI_Index);
    }
    return true;
}

//获取组下对应端口号及模块类型的模块地址
bool XBatGroup::GetVIndexList(int port, std::vector<int> &vctV) {
    int iV_Index = m_tGrp.tGroupInfo.iV_Index;
    if (m_tGrp.tGroupInfo.iVPortIndex != port) {
        return true;
    }
    if ((iV_Index & 0xf0) != 0) {
        for (int i = 0; i < 4; i++) {
            int tmpIndex = (iV_Index >> (i * 4)) & 0x0F;
            if (tmpIndex != 0) {
                vctV.push_back(tmpIndex);
            }
        }
    } else if (m_tGrp.tGroupInfo.iV_Index != 0){
        vctV.push_back(m_tGrp.tGroupInfo.iV_Index);
    }
    return true;
}

/*--------------------------------测试参数 Get / Set -----------------------------------*/
int XBatGroup::getRNextTime() {
    int timeCnt = GetTodayMorningCount();
    int dayTimeCnt = 24 * 60 * 60;
    m_tGrp.tGroupParam.iRMeasurNextDay = timeCnt + m_tGrp.tGroupParam.iRMeasurePeriod * dayTimeCnt + m_tGrp.tGroupParam.iRMeasureDayTime;
    return m_tGrp.tGroupParam.iRMeasurNextDay;
}

void XBatGroup::increaseRNextDay(bool bManual) {
    //先获取最新数据
    m_pTableGroupParam->GetOne(m_tGrp.tGroupParam);
    int timeCnt = GetSystemTimeCount();
    m_tGrp.tGroupParam.iRMeasurPreDay = timeCnt;
    if (bManual) {
        m_tGrp.tGroupParam.iRMeasurNextDay = getRNextTime();
    }

    //更新数据库
    m_pTableGroupParam->Set(m_tGrp.tGroupParam);//再更新

    return;
}

bool XBatGroup::GetGroupParam(T_GroupParam &data) {
    m_pTableGroupParam->GetOne(data);
    m_tGrp.tGroupParam = data;
    return true;
}

bool XBatGroup::SetRParam(const T_GroupParam &data, bool bSetDefault) {
    //先获取最新数据
    m_pTableGroupParam->GetOne(m_tGrp.tGroupParam);

    //再更新
    m_tGrp.tGroupParam.iRMeasurePeriod = data.iRMeasurePeriod;
    m_tGrp.tGroupParam.iRMeasureDayTime = data.iRMeasureDayTime;
    //计算下一个测试天：从当前天加上周期天
    int timeCnt = GetTodayMorningCount();
    int dayTimeCnt = 24 * 60 * 60;
    if (bSetDefault) {
        m_tGrp.tGroupParam.iRMeasureDayTime = 23 * 60 * 60;//计划测试时间 缺省值 是 23：00：00 的秒数
        m_tGrp.tGroupParam.iRMeasurePeriod = 30;  //计划周期 缺少值是 30
        m_tGrp.tGroupParam.iRMeasurPreDay = 0;  //上次测试时间 缺少是 0
        m_tGrp.tGroupParam.iRMeasurNextDay =
                timeCnt + m_tGrp.tGroupParam.iRMeasurePeriod * dayTimeCnt + m_tGrp.tGroupParam.iRMeasureDayTime;
        m_tGrp.tGroupParam.iPeriodOnCharge = 60;
        m_tGrp.tGroupParam.iRetryCollectCnt = 2;
        m_tGrp.tGroupParam.fIChargeCondition = 5;
    } else {
        if (data.iRMeasurePeriod == 0) {
            //表示 不执行自动测试
            m_tGrp.tGroupParam.iRMeasurNextDay = 0;
        } else {
            m_tGrp.tGroupParam.iRMeasurNextDay = timeCnt + data.iRMeasurePeriod * dayTimeCnt + data.iRMeasureDayTime;
        }
    }

    //更新数据库
    m_pTableGroupParam->Set(m_tGrp.tGroupParam);
    return true;
}

bool XBatGroup::SetOtherParam(const T_GroupParam &param) {
    //先获取最新数据
    m_pTableGroupParam->GetOne(m_tGrp.tGroupParam);
    m_tGrp.tGroupParam.iRetryCollectCnt = param.iRetryCollectCnt;
    m_tGrp.tGroupParam.iPeriodOnCharge = param.iPeriodOnCharge;
    m_tGrp.tGroupParam.fIChargeCondition = param.fIChargeCondition;

    //更新数据库
    m_pTableGroupParam->Set(m_tGrp.tGroupParam);

    return true;
}

//校准 接口, 电阻 / 电压 / 温度 / 电流/电流二次校准 / 恢复出厂设置
float XBatGroup::CaliR(int portIdx, int rIdx, E_R_TEST_TYPE type, float caliValue) {
    float result = ERROR_DATA_VALUE;
    XBusPort *pXBusPort = XBusPort::Inst(portIdx);
    if (pXBusPort == nullptr) {
        return result;
    }

    T_PortR &portR = m_tGrp.mapPortR[portIdx];
    if (rIdx != 0) {//非零--校准单个模块
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (rStatus.iIndex != rIdx) {
                continue;
            }
            MeasureThreadPause();
            switch (type) {
                case TEST_R_R:
                    if ((GetSystemTimeCount() < rStatus.iRLatestTime || GetSystemTimeCount() - rStatus.iRLatestTime >= R_TEST_MAX_TIME) && rStatus.fT < 40) {
                        pXBusPort->CaliRSensorRestoreR(rIdx);
                        msleep(2000);
                        if (pXBusPort->CaliRSensor(rIdx, type, caliValue,  rStatus.fR)) {
                            result = rStatus.fR;
                            rStatus.iRLatestTime = GetSystemTimeCount();

                            int batIndex = 1;
                            for (auto &iter : m_tGrp.mapPortR) {
                                int portIndex = iter.first;
                                T_PortR &portR = iter.second;
                                for (T_RStatus &rStatus : portR.vctRStatus) {
                                    if (portIndex == portIdx && rStatus.iIndex == rIdx) {
                                        break;
                                    }
                                    batIndex++;
                                }
                            }
                            updateNorth(Res_Single_BAT_R, rStatus.fR, batIndex);
                            m_pTableRModInfo->SetRByGroupAndIndex(m_iGroupIndex, batIndex, rStatus.fR);
                        } else {
                            result = ERROR_DATA_VALUE;
                        }
                    }
                    break;
                case TEST_R_V:
                    pXBusPort->CaliRSensorRestoreV(rIdx);
                    msleep(2000);
                    if (pXBusPort->CaliRSensor(rIdx, type, caliValue,  rStatus.fV)) {
                        result = rStatus.fV;
                        if (fabs(caliValue - result) > 0.1) {
                            //判断为校准返回值有误，重新采集
                            msleep(1000);
                            result = MeasureV(portIdx, rIdx);
                        }
                    }
                    break;
                case TEST_R_T:
                    pXBusPort->CaliRSensorRestoreT(rIdx);
                    msleep(2000);
                    if ( pXBusPort->CaliRSensor(rIdx, type, caliValue,  rStatus.fT)) {
                        result = rStatus.fT;
                        if (fabs(caliValue - result) > 0.1) {
                            //判断为校准返回值有误，重新采集
                            msleep(1000);
                            result = MeasureT(portIdx, rIdx);
                        }
                    }
                    break;
                default:
                    break;
            }
            MeasureThreadRestart();
            return result;
        }
    }

    //校准全部模块
    MeasureThreadPause();
    m_bCaliStop = false;
    for (T_RStatus &rStatus : portR.vctRStatus) {
        if (m_bCaliStop) {
            //判断是否要中断校准
            break;
        }
        switch (type) {
            case TEST_R_R:
                pXBusPort->CaliRSensor(rStatus.iIndex, type, caliValue, rStatus.fR);
                break;
            case TEST_R_V:
                pXBusPort->CaliRSensor(rStatus.iIndex, type, caliValue, rStatus.fV);
                break;
            case TEST_R_T:
                pXBusPort->CaliRSensor(rStatus.iIndex, type, caliValue, rStatus.fT);
                break;
            default:
                break;
        }
        result = rStatus.iIndex;
    }

    MeasureThreadRestart();
    return result;
}

float XBatGroup::RestoreR(int portIdx, int rIdx) {
    float result = ERROR_DATA_VALUE;
    XBusPort *pXBusPort = XBusPort::Inst(portIdx);
    if (pXBusPort == nullptr) {
        return result;
    }

    if (rIdx != 0) {//非零--恢复出厂设置单个模块
        pXBusPort->CaliRSensorRestoreAll(rIdx, result);
        return result;
    }

    std::vector<int> vctR;
    if (!GetRIndexList(portIdx, vctR)) {
        return result;
    }

    m_bCaliStop = false;
    for (auto &v : vctR) {
        if (m_bCaliStop) {
            //判断是否要中断校准
            break;
        }
        pXBusPort->CaliRSensorRestoreAll(v, result);
        result = v;
    }
    return result;
}

float XBatGroup::CaliI(int portIdx, int iIdx, E_I_TEST_TYPE type, float caliValue) {
    float result = ERROR_DATA_VALUE;
    XBusPort *pXBusPort = XBusPort::Inst(portIdx);
    if (pXBusPort == nullptr) {
        return result;
    }

    MeasureThreadPause();
    pXBusPort->CaliISensor(iIdx, type, caliValue, result);
    MeasureThreadRestart();
    return result;
}

float XBatGroup::RestoreI(int portIdx, int iIdx) {
    float result = ERROR_DATA_VALUE;
    XBusPort *pXBusPort = XBusPort::Inst(portIdx);
    if (pXBusPort == nullptr) {
        return result;
    }
    MeasureThreadPause();
    pXBusPort->CaliISensorRestore(iIdx, result);
    MeasureThreadRestart();
    return result;
}

float XBatGroup::CaliV(int portIdx, int iIdx, E_I_TEST_TYPE type, float caliValue) {
    float result = ERROR_DATA_VALUE;
    XBusPort *pXBusPort = XBusPort::Inst(portIdx);
    if (pXBusPort == nullptr) {
        return result;
    }

    MeasureThreadPause();
    if (pXBusPort->CaliVSensor(iIdx, type, caliValue, m_tGrp.tGroupStatus.fV)) {
        result = m_tGrp.tGroupStatus.fV;
    }
    MeasureThreadRestart();
    return result;
}

float XBatGroup::RestoreV(int portIdx, int iIdx) {
    float result = ERROR_DATA_VALUE;
    XBusPort *pXBusPort = XBusPort::Inst(portIdx);
    if (pXBusPort == nullptr) {
        return result;
    }

    if (pXBusPort->CaliVSensorRestore(iIdx, m_tGrp.tGroupStatus.fV)) {
        result = m_tGrp.tGroupStatus.fV;
    }
    return result;
}

void XBatGroup::CaliAllStop() {
    m_bCaliStop = true;
}

//手动采集接口, 电阻 / 电压 / 温度 / 电流
//手动采集下，需要先暂停自动采集线程，采集完成，再恢复
bool XBatGroup::MeasureVandT(int portIdx, int rIndex, float &V, float &T) {
    if (portIdx < 0 || portIdx >= XBUS_MAX_COM_NUM || m_tGrp.mapPortR[portIdx].iRCount == 0) {
        return false;
    }
    MeasureThreadPause();
    T_PortR &portR = m_tGrp.mapPortR[portIdx];
    for (T_RStatus &rStatus : portR.vctRStatus) {
        if (rStatus.iIndex == rIndex) {
            rStatus.iUpdatedTime = GetSystemTimeCount();
            XBusPort::Inst(portIdx)->MeasureVandT(rIndex, V, T);
            break;
        }
    }
    MeasureThreadRestart();
    return true;
}

float XBatGroup::MeasureV(int portIdx, int rIndex) {
    if (!ContainPort(portIdx)) {
        return ERROR_DATA_VALUE;
    }
    MeasureThreadPause();
    float V = ERROR_DATA_VALUE;
    int batIndex = 1;
    T_PortR &portR = m_tGrp.mapPortR[portIdx];
    for (T_RStatus &rStatus : portR.vctRStatus) {
        if (rStatus.iIndex == rIndex) {
            rStatus.iUpdatedTime = GetSystemTimeCount();
            rStatus.fV = XBusPort::Inst(portIdx)->MeasureV(rIndex);
            V = rStatus.fV;
            updateNorth(Res_Single_BAT_V, rStatus.fV, batIndex);
            break;
        }
        batIndex++;
    }
    MeasureThreadRestart();
    updateVAverage();
    return V;
}

float XBatGroup::MeasureT(int portIdx, int rIndex) {
    if (!ContainPort(portIdx)) {
        return 0;
    }
    MeasureThreadPause();
    float T = 0;
    int batIndex = 1;
    T_PortR &portR = m_tGrp.mapPortR[portIdx];
    for (T_RStatus &rStatus : portR.vctRStatus) {
        if (rStatus.iIndex == rIndex) {
            rStatus.iUpdatedTime = GetSystemTimeCount();
            rStatus.fT = XBusPort::Inst(portIdx)->MeasureT(rIndex);
            T = rStatus.fT;
            updateNorth(Res_Single_BAT_T, rStatus.fT, batIndex);
            break;
        }
        batIndex++;
    }
    MeasureThreadRestart();
    return T;
}

//测量端口下指定地址的电阻
bool XBatGroup::MeasureR(int portIdx, int rIndex, float &R, string &errMsg) {
    if (!ContainPort(portIdx)) {
        errMsg = "端口错误，手动测试失败";
        return false;
    }

    int batIndex = 1;
    for (auto &iter : m_tGrp.mapPortR) {
        int portIndex = iter.first;
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (portIndex == portIdx && rStatus.iIndex == rIndex) {
                break;
            }
            batIndex++;
        }
    }
    T_PortR &portR = m_tGrp.mapPortR[portIdx];
    R = -1;

    for (T_RStatus &rStatus : portR.vctRStatus) {
        if (rStatus.iIndex == rIndex) {
            int curTime = GetSystemTimeCount();
            int timeCnt = curTime - rStatus.iRLatestTime;
            if (timeCnt >0 && timeCnt < R_TEST_MAX_TIME) {
                errMsg = "内阻测试时间间隔过短，请稍后再试";
                return false;
            }
            if (rStatus.fT >= 40) {
                errMsg = "模块温度过高，请稍后再试";
                return false;
            }
            rStatus.iRLatestTime = curTime;
            rStatus.iUpdatedTime = curTime;
            MeasureThreadPause();
            BatManager::Inst()->SetStatus(BAT_R_TEST);
            rStatus.fR = XBusPort::Inst(portIdx)->MeasureR(rIndex);
            updateNorth(Res_Single_BAT_R, rStatus.fR, batIndex);
            m_pTableRModInfo->SetRByGroupAndIndex(m_iGroupIndex, batIndex, rStatus.fR);
            BatManager::Inst()->SetStatus(BAT_IDLE);
            R = rStatus.fR;
            MeasureThreadRestart();
            break;
        }
        batIndex++;
    }
    if (R < 0) {
        return false;
    }
    updateRAverage();
    return true;
}

float XBatGroup::MeasureAllR() {
    MeasureThreadPause();
    BatManager::Inst()->SetStatus(BAT_R_TEST);
    m_eStatus = R_COL_TEST;
    //1.先测量
    int insertTime = GetSystemTimeCount();
    int batIndex = 1;
    for (auto &iter : m_tGrp.mapPortR) {
        int portIndex = iter.first;
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (!m_MeasureThread.bRun) {
                m_eStatus = R_TEST_IDLE;
                return 0;
            }
            if (rStatus.fT > 40) {
                continue;
            }
            int curTime = GetSystemTimeCount();
            int timeCnt = curTime - rStatus.iRLatestTime;
            if (timeCnt > R_TEST_MAX_TIME || timeCnt < 0) {
                rStatus.iRLatestTime = curTime;
                rStatus.iUpdatedTime = curTime;
                rStatus.fR = XBusPort::Inst(portIndex)->MeasureR(rStatus.iIndex);
                m_pTableRModInfo->SetRByGroupAndIndex(m_iGroupIndex, batIndex, rStatus.fR);
                updateNorth(Res_Single_BAT_R, rStatus.fR, batIndex);
            }
            batIndex++;
        }
    }
    updateRAverage();
    MeasureThreadRestart();
    BatManager::Inst()->SetStatus(BAT_IDLE);
    m_eStatus = R_TEST_IDLE;
    increaseRNextDay(true);
    return 0;
}

bool XBatGroup::MeasureVandT() {
    float V_sum = 0;
    int R_cnt = 0;
    int batIndex = 1;
    for (auto &iter : m_tGrp.mapPortR) {
        int portIndex = iter.first;
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            XBusPort::Inst(portIndex)->MeasureVandT(rStatus.iIndex, rStatus.fV, rStatus.fT);

            rStatus.iUpdatedTime = GetSystemTimeCount();
            if (rStatus.fV > 0.000001) {
                V_sum += rStatus.fV;
                R_cnt++;
            }
            updateNorth(Res_Single_BAT_V, rStatus.fV, batIndex);
            updateNorth(Res_Single_BAT_T, rStatus.fT, batIndex);
            batIndex++;
        }
    }

    int sensorAddr = m_tGrp.tGroupInfo.iV_Index;
    if (sensorAddr == 0) {
        m_tGrp.tGroupStatus.fV = V_sum;
    }
    updateNorth(Res_Group_V, m_tGrp.tGroupStatus.fV, 0);
    m_tGrp.tGroupStatus.fVAverage = V_sum / R_cnt;
    return true;
}

float XBatGroup::MeasureI(int port, int index) {
    float fI = ERROR_DATA_VALUE;
    if (port >= 0 && port < XBUS_MAX_COM_NUM && index > 0 && index <= I_COUNT_MAX) {
        MeasureThreadPause();
        fI = XBusPort::Inst(port)->MeasureI(index);
        MeasureThreadRestart();
    }
    return fI;
}

float XBatGroup::MeasureGV() {
    int sensorAddr = m_tGrp.tGroupInfo.iV_Index;
    int sensorPort = m_tGrp.tGroupInfo.iVPortIndex;
    if (sensorPort >= 0 && sensorPort < XBUS_MAX_COM_NUM && sensorAddr > 0 && sensorAddr <= I_COUNT_MAX) {
        MeasureThreadPause();
        float totalVolt = 0;
        for (int i = 0; i < 4; i++) {
            int tIndex = (sensorAddr >> (i * 4)) & 0x0F;
            if (tIndex != 0) {
                int tPort = (sensorPort >> (i * 4)) & 0x0F;
                float fV = ERROR_DATA_VALUE;
                XBusPort* pXbus = XBusPort::Inst(tPort);
                if (pXbus != nullptr) {
                    fV = pXbus->MeasureGV(tIndex);
                } else {
                    fV = 0;
                }
                if (fV > ERROR_DATA_VALUE) {//采集电流成功，则将数值改变
                    totalVolt += fV;
                } else {
                    totalVolt = ERROR_DATA_VALUE;
                    break;
                }
            }
        }
        m_tGrp.tGroupStatus.fV = totalVolt;
        updateNorth(Res_Group_V, m_tGrp.tGroupStatus.fV, 0);
        MeasureThreadRestart();
    }
    return m_tGrp.tGroupStatus.fV;
}

//自动采集接口 V and T / R / I，实现采集的高度封装
bool XBatGroup::autoMeasureVandT() {
    float V_sum = ERROR_DATA_VALUE;
    int R_cnt = 0;
    int batIndex = 1;
    int curTime = GetSystemTimeCount();
    bool bWorking = true;
    for (auto &iter : m_tGrp.mapPortR) {
        int portIndex = iter.first;
        T_PortR &portR = iter.second;
        XBusPort *xbusPort = XBusPort::Inst(portIndex);
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (!m_MeasureThread.bRun || m_MeasureThread.m_bPause) {
                return false;
            }

            if (!xbusPort->MeasureVandT(rStatus.iIndex, rStatus.fV, rStatus.fT)) {
                rStatus.bWorking = false;
                BatManager::Inst()->GetWorkingStatus();
                bWorking = false;
            } else {
                if (V_sum < 0) {
                    V_sum = rStatus.fV;
                } else {
                    V_sum += rStatus.fV;
                }
                R_cnt++;
                rStatus.bWorking = true;
            }
            updateNorth(Res_Single_BAT_V, rStatus.fV, batIndex);
            updateNorth(Res_Single_BAT_T, rStatus.fT, batIndex);
            updateNorth(Res_Single_BAT_R, rStatus.fR, batIndex);

            rStatus.iUpdatedTime = curTime;
            batIndex++;
        }
    }

    int sensorAddr = m_tGrp.tGroupInfo.iV_Index;
    if (sensorAddr == 0) {
        if (!bWorking) {
            m_tGrp.tGroupStatus.fV = ERROR_DATA_VALUE;
        } else {
            m_tGrp.tGroupStatus.fV = V_sum;
        }
    }
    updateNorth(Res_Group_V, m_tGrp.tGroupStatus.fV, 0);
    m_tGrp.tGroupStatus.fVAverage = V_sum / R_cnt;
    return true;
}

bool XBatGroup::autoMeasureR() {
    if (m_tGrp.tGroupParam.iRMeasurePeriod == 0) {
        return false;//周期为0，不做内阻测试
    }
    int nowTime = GetSystemTimeCount();
    int RCollectTime = m_tGrp.tGroupParam.iRMeasurNextDay;
    if (RCollectTime - nowTime > 0) {
        int dayTimeCnt = 24 * 60 * 60;
        //计算下一个测试天：从当前天加上周期天
        int timeCnt = GetTodayMorningCount() + m_tGrp.tGroupParam.iRMeasureDayTime;
        int iRMeasurePeriod =  m_tGrp.tGroupParam.iRMeasurePeriod * dayTimeCnt;
        if (RCollectTime - timeCnt > iRMeasurePeriod + 3600) {
            //当前时间与下次执行时间差大于周期时间，并且超过1小时，认为是后台修改了时间，将重新计算下次执行时间
            //先获取最新数据
            m_pTableGroupParam->GetOne(m_tGrp.tGroupParam);
            m_tGrp.tGroupParam.iRMeasurNextDay = timeCnt + iRMeasurePeriod;

            //更新数据库
            m_pTableGroupParam->Set(m_tGrp.tGroupParam);
            Errorf("autoMeasureR time reset");
        }
        return false;
    }

    //非浮充状态，不做内阻测试
    if (m_tGrp.tGroupStatus.eChargeStatus != BAT_STATUS_CHARGE_FC) {
        return false;
    }
    //组内电池有温度告警，不做测试
    for (auto &iter : m_tGrp.mapAlarmList) {
        T_AlarmHistory alarmHistory;
        parseAlarmKey(iter.first, alarmHistory.iGroupIndex, alarmHistory.iPortIndex, alarmHistory.iSensorType,
                      alarmHistory.iSensorIndex, alarmHistory.iAlarmType);
        if (alarmHistory.iAlarmType != ALARM_T_BATTERY_TOO_LARGE && alarmHistory.iAlarmType != ALARM_T_BATTERY_TOO_SMALL) {
            continue;
        }
        for (auto &acIter : iter.second) {
            if (acIter.iRestoreTime <= 0) {
                return false;
            }
        }
    }

    m_eStatus = R_AUTO_TEST;
    int batIndex = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        int portIndex = iter.first;
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (!m_MeasureThread.bRun || m_MeasureThread.m_bPause) {
                increaseRNextDay(false);
                m_eStatus = R_TEST_IDLE;
                updateRAverage();
                return false;
            }
            batIndex++;
            if ((m_tGrp.tThreshold.fVGroupMax > 0 &&
                 (rStatus.fT > m_tGrp.tThreshold.fTMax || rStatus.fT < m_tGrp.tThreshold.fTMin)) || rStatus.fT > 40) {
                //当设置有阀值并且温度超出告警阀值，或电池温度超过40℃，不做测试
                continue;
            }
            int curTime = GetSystemTimeCount();
            int timeCnt = curTime - rStatus.iRLatestTime;
            if (timeCnt > R_TEST_MAX_TIME || timeCnt < 0) {
                rStatus.fR = XBusPort::Inst(portIndex)->MeasureR(rStatus.iIndex);
                if (rStatus.fR <= ERROR_DATA_VALUE) {
                    rStatus.bWorking = false;
                    BatManager::Inst()->GetWorkingStatus();
                } else {
                    rStatus.bWorking = true;
                }
                rStatus.iRLatestTime = curTime;
                rStatus.iUpdatedTime = curTime;
                updateNorth(Res_Single_BAT_R, rStatus.fR, batIndex);
                m_pTableRModInfo->SetRByGroupAndIndex(m_iGroupIndex, batIndex, rStatus.fR);
                updateRAverage();
            }
        }
    }
    getRNextTime();
    increaseRNextDay(true);
    m_eStatus = R_TEST_IDLE;
    updateRAverage();
    return true;
}

bool XBatGroup::autoMeasureI() {
    int sensorAddr = m_tGrp.tGroupInfo.iI_Index;
    int sensorPort = m_tGrp.tGroupInfo.iIPortIndex;
    bool bWorking = true;
    float totalCurrent = ERROR_DATA_VALUE;
    for (int i = 0; i < 4; i++) {
        int tIndex = (sensorAddr >> (i * 4)) & 0x0F;
        if (tIndex != 0) {
            int tPort = (sensorPort >> (i * 4)) & 0x0F;
            float fI = ERROR_DATA_VALUE;
            XBusPort* pXbus = XBusPort::Inst(tPort);
            if (pXbus != nullptr) {
                fI = pXbus->MeasureI(tIndex);
            } else {
                fI = 0;
            }


            if (fI > ERROR_DATA_VALUE) {//采集电流成功，则将数值改变
                if (totalCurrent <= ERROR_DATA_VALUE) {
                    totalCurrent = fI;
                } else {
                    totalCurrent += fI;
                }
                int key = getAlarmKey(tPort, SENSOR_I, tIndex, ALARM_BAT_COMMUNICATION_EXCEPTION);
                restoreAlarm(key);
                key = getAlarmKey(tPort, SENSOR_I, tIndex, ALARM_BAT_MEASURE_FAIL);
                restoreAlarm(key);
            } else if (fI <= ERROR_DATA_VALUE-1) {
                //totalCurrent = ERROR_DATA_VALUE;
                int key = getAlarmKey(tPort, SENSOR_I, tIndex, ALARM_BAT_COMMUNICATION_EXCEPTION);
                bWorking = false;
                setAlarm(key, 0);
            } else {
                bWorking = false;
                int key = getAlarmKey(tPort, SENSOR_I, tIndex, ALARM_BAT_MEASURE_FAIL);
                setAlarm(key, 0);
                key = getAlarmKey(tPort, SENSOR_I, tIndex, ALARM_BAT_COMMUNICATION_EXCEPTION);
                restoreAlarm(key);
            }
        }
    }
    m_tGrp.tGroupStatus.fI = totalCurrent;
    updateNorth(Res_Group_I, m_tGrp.tGroupStatus.fI, 0);
    SetChargeStatus();

    sensorAddr = m_tGrp.tGroupInfo.iV_Index;
    sensorPort = m_tGrp.tGroupInfo.iVPortIndex;
    float totalVolt = 0;
    for (int i = 0; i < 4; i++) {
        int tIndex = (sensorAddr >> (i * 4)) & 0x0F;
        if (tIndex != 0) {
            int tPort = (sensorPort >> (i * 4)) & 0x0F;
            float fV = ERROR_DATA_VALUE;
            XBusPort* pXbus = XBusPort::Inst(tPort);
            if (pXbus == nullptr) {
                continue;
            }

            fV = pXbus->MeasureGV(tIndex);
            if (fV >= 0) {//采集电压成功，则将数值改变
                totalVolt += fV;
                int key = getAlarmKey(tPort, SENSOR_V, tIndex, ALARM_BAT_COMMUNICATION_EXCEPTION);
                restoreAlarm(key);
                key = getAlarmKey(tPort, SENSOR_V, tIndex, ALARM_BAT_MEASURE_FAIL);
                restoreAlarm(key);
                Errorf("MeasureGV fv > 0");
            } else if (fV <= ERROR_DATA_VALUE-1) {//没有接收到任何数据，判断为通讯异常
                totalVolt = ERROR_DATA_VALUE;
                int key = getAlarmKey(tPort, SENSOR_V, tIndex, ALARM_BAT_COMMUNICATION_EXCEPTION);
                bWorking = false;
                setAlarm(key, 0);
            } else {//接收到数据，但是数据不正确，判断为模块与传感器连接异常
                bWorking = false;
                totalVolt = ERROR_DATA_VALUE;
                int key = getAlarmKey(tPort, SENSOR_V, tIndex, ALARM_BAT_MEASURE_FAIL);
                setAlarm(key, 0);
                key = getAlarmKey(tPort, SENSOR_V, tIndex, ALARM_BAT_COMMUNICATION_EXCEPTION);
                restoreAlarm(key);
            }
        }
    }
    if (sensorAddr != 0) {
        m_tGrp.tGroupStatus.fV = totalVolt;
        updateNorth(Res_Group_V, m_tGrp.tGroupStatus.fV, 0);
    }
    m_tGrp.tGroupStatus.bWorking = bWorking;
    SetChargeStatus();
    return true;
}

//采集线程管理
void XBatGroup::MeasureThreadStop() {
    m_MeasureThread.bRun = false;
    m_AlarmThread.bRun = false;
}

void XBatGroup::MeasureThreadPause() {
    m_MeasureThread.m_bPause = true;
    m_AlarmThread.m_bPause = true;
    while (!m_MeasureThread.m_bPauseFlag || !m_AlarmThread.m_bPauseFlag) {
        msleep(100);
    }
}

void XBatGroup::MeasureThreadRestart() {
    m_MeasureThread.m_bPause = false;
    m_AlarmThread.m_bPause = false;
}

void XBatGroup::MeasureThreadProcess() {
    int lastMeasureTime = 0;
    long curTime = 0;
    int timeCount = 0;
    std::this_thread::sleep_for(std::chrono::seconds(3));
    while (m_MeasureThread.bRun) {
        if (m_MeasureThread.m_bPause || m_pNorService->NorthTimeout()) {
            m_MeasureThread.m_bPauseFlag = true;
            std::this_thread::sleep_for(std::chrono::milliseconds(1000));
            continue;
        }
        m_MeasureThread.m_bPauseFlag = false;
        curTime = GetSystemTimeCount();
        timeCount = m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_DISCHARGE ? 1 : m_tGrp.tGroupParam.iPeriodOnCharge;
        if (curTime > lastMeasureTime && curTime - lastMeasureTime < timeCount) {//针对系统时间被修改的情况
            std::this_thread::sleep_for(std::chrono::milliseconds(200));
            continue;
        }
        lastMeasureTime = curTime;
        autoMeasureVandT();
        autoMeasureI();
        BatManager::Inst()->GetWorkingStatus();
        updateAlarmCache();
    }

    Errorf("MeasureThreadProcess threadStop, group:%d", m_iGroupIndex);
    m_MeasureThread.bFinishFlag = true;
}

void XBatGroup::HistoryDataThreadProcess() {
#ifdef TSDB
    int r_cnt, i_cnt;
    GetRICnt(r_cnt, i_cnt);
    if (r_cnt == 0 && i_cnt == 0) {
        Errorf("HistoryDataThreadProcess stop, group %d no R and I", m_iGroupIndex);
        m_HistoryThread.bFinishFlag = true;
        return;
    }

    long curTime = 0;
    int timeCount = 0;
    int updateTime = 0;
    GetLastRFromDataBase();
    msleep(5000);
    UpdateVandT();
    int isGetAllCount = 0;
    string path = "/xbrother/data/group" + to_string(m_iGroupIndex) + ".tmp";
    string gv_res_id = getResourceId(Res_Group_V, 0);
    string gi_res_id = getResourceId(Res_Group_I, 0);
    bool fist_discharge = false;
    while (m_HistoryThread.bRun) {
        timeCount = m_iPeriodOnOtherTime;//默认15min存储一次数据
        curTime = GetSystemTimeCount();
        if (m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
            timeCount = m_iPeriodOnDischargeTime;//充放电情况下10s存储一次
            if (!fist_discharge) {
                fist_discharge = true;
                GetBatAllVolumeAndTime();
                TConfigParam param;
                XtsdbGetConfig(param);//获取配置
                param.iMaxSpotMemoryCount = 10;
                XtsdbSetConfig(param);//更新配置

            }
        } else {
            if (fist_discharge) {
                fist_discharge = false;
                TConfigParam param;
                XtsdbGetConfig(param);//获取配置
                param.iMaxSpotMemoryCount = 1;
                XtsdbSetConfig(param);//更新配置
            }

            if (curTime - updateTime > 10) {
                UpdateRemainVolume();
                updateTime = curTime;
            }
            if (m_tGrp.tGroupStatus.fI > ERROR_DATA_VALUE && CanAccess(path)) {
                RemoveFile(path);
            }
        }

        if (curTime % timeCount != 0) {
            msleep(500);
            continue;
        }

        std::list<TDataUnit> dataList;
        TDataUnit dataUnit;
        dataUnit.iTstamp = curTime;
        dataUnit.dataType = 4;
        dataUnit.sPointId = gv_res_id;//组电压
        dataUnit.val_.floatVal = m_tGrp.tGroupStatus.fV;
        dataList.push_back(dataUnit);

        dataUnit.sPointId = gi_res_id;//组电流
        dataUnit.val_.floatVal = m_tGrp.tGroupStatus.fI;
        dataList.push_back(dataUnit);

        if (m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
            m_tGrp.tGroupStatus.iDischargeTime += timeCount;
            m_tGrp.tGroupStatus.iDischargeVolume += timeCount * fabs(m_tGrp.tGroupStatus.fI);
            string writeStr = to_string( m_tGrp.tGroupStatus.iDischargeVolume) + "_" + to_string( m_tGrp.tGroupStatus.iDischargeTime);
            if (!CanAccess(path)) {
                string cmd = "touch " + path;
                ExecCmdWithoutResult(cmd);
            }
            WriteFile(path, writeStr);
        }

        UpdateRemainVolume();
        int batIndex = 1;
        for (auto &iter : m_tGrp.mapPortR) {
            T_PortR &portR = iter.second;
            for (T_RStatus &rStatus : portR.vctRStatus) {
                if (!m_HistoryThread.bRun) {
                    Errorf("HistoryDataThreadProcess threadStop");
                    m_HistoryThread.bFinishFlag = true;
                    return;
                }
                dataUnit.sPointId = getResourceId(Res_Single_BAT_V, batIndex);//电压
                dataUnit.val_.floatVal = rStatus.fV;
                dataList.push_back(dataUnit);

                dataUnit.sPointId = getResourceId(Res_Single_BAT_R, batIndex);//内阻
                dataUnit.val_.floatVal = rStatus.fR;
                dataList.push_back(dataUnit);

                dataUnit.sPointId = getResourceId(Res_Single_BAT_T, batIndex);//温度
                dataUnit.val_.floatVal = rStatus.fT;
                dataList.push_back(dataUnit);
                batIndex++;
            }
        }
        XtsdbAddData(dataList);
        msleep(8000);
    }
    Errorf("HistoryDataThreadProcess threadStop, group %d", m_iGroupIndex);
    m_HistoryThread.bFinishFlag = true;
#endif
}

void XBatGroup::AlarmThreadProcess() {
    CJsonObject configObj;
    configObj.BindFile("/xbrother/app/xbat/config/config.json");

    CJsonObject globalObj = configObj["global"];
    int alarmFlag = 1;
    globalObj.Get("alarm_ligth", alarmFlag);
    msleep(5000);
    while (m_AlarmThread.bRun) {
        if (m_AlarmThread.m_bPause) {
            m_AlarmThread.m_bPauseFlag = true;
            msleep(5000);
            continue;
        }
        m_AlarmThread.m_bPauseFlag = false;
        msleep(3000);
        updateNorth( Res_Group_R_Count, m_tGrp.tGroupInfo.iRCnt, 0);
        autoMeasureR();
        if (alarmFlag == 1) {
            setAlarmLigth();
        }
    }
    Errorf("AlarmThreadProcess stop group: %d", m_iGroupIndex);
    m_AlarmThread.bFinishFlag = true;
}

//设置告警点灯
void XBatGroup::setAlarmLigth() {
    for (auto &iter : m_tGrp.mapPortR) {
        XBusPort *pXBusPort = XBusPort::Inst(iter.first);
        if (pXBusPort == nullptr) {
            continue;
        }
        pXBusPort->refreshPortState(m_iFlashTimeout);
        //计算各个参数值
        for (T_RStatus &rStatus : iter.second.vctRStatus) {
            if (!m_AlarmThread.bRun || m_AlarmThread.m_bPause) {
                return;
            }
            if (rStatus.fV <= ERROR_DATA_VALUE && rStatus.fT <= ERROR_DATA_VALUE) {
                //判断值异常，为连接异常跳过告警设置
                continue;
            }
            int alarmStatus = rStatus.alarmStatus;
            int ligthStatus = rStatus.ligthStatus;
            if (alarmStatus == 1 && ligthStatus <= 0) {//告警且灯灭情况下
                if (pXBusPort->SetAlarm(rStatus.iIndex, XBUS_AlarmRPreSettingLevel)) {
                    //设置模块告警，并且设置成功则将灯状态置为1：亮
                    rStatus.ligthStatus = 1;
                }
            }
            if (alarmStatus == 0 && ligthStatus == 1) {//无告警并且灯亮
                if (pXBusPort->ClearAlarm(rStatus.iIndex)) {
                    //清除模块告警，并且设置成功则将灯状态置为0：灭
                    rStatus.ligthStatus = 0;
                }
            }
        }
    }
}

//设置告警
void XBatGroup::setAlarm(int key, float alarmValue) {
    if (m_tGrp.mapAlarmList.find(key) != m_tGrp.mapAlarmList.end()) {
        std::vector <T_AlarmCache> &alarmList = m_tGrp.mapAlarmList[key];
        for (T_AlarmCache &alarmCache : alarmList) {
            if (alarmCache.iAlarmTime > 0 && alarmCache.iRestoreTime == 0) {
                return;
            }
        }
    }
    T_AlarmCache alarm;
    alarm.fAlarmValue = alarmValue;
    alarm.iAlarmTime = GetSystemTimeCount();
    alarm.iRestoreTime = 0;

    m_tGrp.mapAlarmList[key].push_back(alarm);
}

//恢复告警
void XBatGroup::restoreAlarm(int key) {
    if (m_tGrp.mapAlarmList.find(key) != m_tGrp.mapAlarmList.end()) {
        std::vector <T_AlarmCache> &alarmList = m_tGrp.mapAlarmList[key];
        for (T_AlarmCache &alarmCache : alarmList) {
            if (alarmCache.iRestoreTime == 0) {
                alarmCache.iRestoreTime = GetSystemTimeCount();
                break;
            }
        }
    }
}

//整理测量结果
void XBatGroup::updateAlarmCache() {
    int key = 0;
    int alarmCount = 0;
    E_XBUSPROTOCOL eCode = XBUS_AlarmClear;

    //如果设置了告警参数，检测组电压上下限
    int batGroupChargeCurrentH = 0;//充电电流过高 正常=0，告警=1
    int batGroupDischargeCurrentH = 0;//放电电流过高 正常=0，告警=1
    if (m_tGrp.tThreshold.fVGroupMax > ERROR_DATA_VALUE) {
        key = getAlarmKey(0, SENSOR_R, 0, ALARM_V_GROUP_TOO_LARGE);
        if (m_tGrp.tGroupStatus.fV > m_tGrp.tThreshold.fVGroupMax) {
            setAlarm(key, m_tGrp.tGroupStatus.fV);
        } else {
            restoreAlarm(key);
        }
        key = getAlarmKey(0, SENSOR_R, 0, ALARM_V_GROUP_TOO_SMALL);
        if (m_tGrp.tGroupStatus.fV < m_tGrp.tThreshold.fVGroupMin && m_tGrp.tGroupStatus.fV > ERROR_DATA_VALUE) {
            setAlarm(key, m_tGrp.tGroupStatus.fV);
        } else {
            restoreAlarm(key);
        }

        key = getAlarmKey(0, SENSOR_R, 0, ALARM_I_CHARGE_TOO_LARGE);
        if (m_tGrp.tGroupStatus.fI > m_tGrp.tThreshold.fIChargeMax) {//充电电流过高
            setAlarm(key, m_tGrp.tGroupStatus.fI);
            batGroupChargeCurrentH = 1;
        } else {
            restoreAlarm(key);
        }

        key = getAlarmKey(0, SENSOR_R, 0, ALARM_I_DISCHARGE_TOO_LARGE);
        if (m_tGrp.tGroupStatus.fI < 0 && m_tGrp.tGroupStatus.fI > ERROR_DATA_VALUE
            && fabs(m_tGrp.tGroupStatus.fI) > m_tGrp.tThreshold.fIDischargeMax) {//放电电流过高
            batGroupDischargeCurrentH = 1;
            setAlarm(key, m_tGrp.tGroupStatus.fI);
        } else {
            restoreAlarm(key);
        }
    }
    updateNorth(Res_Group_ChargeCurrentH, batGroupChargeCurrentH, 0);
    updateNorth(Res_Group_DischargeCurrentH, batGroupDischargeCurrentH, 0);

    int portIndex;
    int batGroupVoltUneven = 0;//电压不均 	正常=0，告警=1
    int batGroupResistanceUneven = 0;//内阻不均 正常=0，告警=1

    int batIndex = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        portIndex = iter.first;
        T_PortR &portR = iter.second;
        XBusPort *pXBusPort = XBusPort::Inst(portIndex);
        if (pXBusPort == nullptr) {
            continue;
        }
        //计算各个参数值
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (!m_MeasureThread.bRun || m_MeasureThread.m_bPause) {
                return;
            }
            batIndex ++;
            rStatus.fRChangeRate = calcRChangeRate(rStatus.fR);
            rStatus.fREquilibrium = calcREquilibrium(rStatus.fR);
            rStatus.fVEquilibrium = calcVEquilibrium(rStatus.fV);

            //判断电压、温度、内阻值是否正常，如果值全部小于0，判断为通讯异常
            key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_BAT_COMMUNICATION_EXCEPTION);
            if (rStatus.fV <= ERROR_DATA_VALUE && rStatus.fT <= ERROR_DATA_VALUE) {
                setAlarm(key, 0);
                continue;
            } else {
                restoreAlarm(key);
            }

            //没有设置阀值参数，跳过告警检查
            if (m_tGrp.tThreshold.fVGroupMax <= ERROR_DATA_VALUE) {
                continue;
            }
            alarmCount = 0;
            eCode = XBUS_AlarmClear;

            if (rStatus.fR > 0) {//内阻小于0的时候意味着尚未采集到内阻值，不做检查
                //检查电阻告警
                key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_R_CHANGE_TOO_LARGE);
                if (rStatus.fRChangeRate > m_tGrp.tThreshold.fRChangeMax) {
                    setAlarm(key, rStatus.fRChangeRate);
                    eCode = XBUS_AlarmRPreSettingLevel;
                    alarmCount++;
                } else {
                    restoreAlarm(key);
                }

                //电阻均衡度
                key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_R_EQUILIBRIUM_TOO_LARGE);
                if (fabs(rStatus.fREquilibrium) > m_tGrp.tThreshold.fREquilibriumMax &&
                    rStatus.fREquilibrium > ERROR_DATA_VALUE) {
                    setAlarm(key, rStatus.fREquilibrium);
                    batGroupResistanceUneven = 1;
                    updateNorth(Res_Group_ResistanceUneven, batGroupResistanceUneven, 0);
                    eCode = XBUS_AlarmRPreSettingLevel;
                    alarmCount++;
                } else {
                    restoreAlarm(key);
                }
            }

            //检查电压告警
            //电压均衡度
            key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_V_EQUILIBRIUM_TOO_LARGE);
            if (fabs(rStatus.fVEquilibrium) > m_tGrp.tThreshold.fVEquilibriumMax &&
                rStatus.fVEquilibrium > ERROR_DATA_VALUE) {
                setAlarm(key, rStatus.fVEquilibrium);
                batGroupVoltUneven = 1;
                updateNorth(Res_Group_VoltUneven, batGroupVoltUneven, 0);
                eCode = XBUS_AlarmVHigh;
                alarmCount++;
            } else {
                restoreAlarm(key);
            }

            //浮充状态
            if (m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_CHARGE_FC) {
                key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_V_FC_TOO_LARGE);
                if (rStatus.fV > m_tGrp.tThreshold.fVFcMax) {
                    setAlarm(key, rStatus.fV);
                    eCode = XBUS_AlarmVHigh;
                    alarmCount++;
                } else {
                    restoreAlarm(key);
                }

                key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_V_FC_TOO_SMALL);
                if (rStatus.fV < m_tGrp.tThreshold.fVFcMin && rStatus.fV > ERROR_DATA_VALUE) {
                    setAlarm(key, rStatus.fV);
                    eCode = XBUS_AlarmVLow;
                    alarmCount++;
                } else {
                    restoreAlarm(key);
                }
            }

            //充电状态
            if (m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_CHARGE_JC) {
                key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_V_CHARGE_TOO_LARGE);
                if (rStatus.fV > m_tGrp.tThreshold.fVChargeMax) {
                    setAlarm(key, rStatus.fV);//充电电压过大
                    eCode = XBUS_AlarmVHigh;
                    alarmCount++;
                } else {
                    restoreAlarm(key);
                }
            }

            //放电状态
            if (m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
                key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_V_DISCHARGE_TOO_SMALL);
                if (rStatus.fV > 0 && rStatus.fV < m_tGrp.tThreshold.fVDischargeMin) {
                    setAlarm(key, rStatus.fV);//放电电压过小
                    eCode = XBUS_AlarmVHigh;
                    alarmCount++;
                } else {
                    restoreAlarm(key);
                }
            }

            //检查温度告警
            key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_T_BATTERY_TOO_LARGE);
            if (rStatus.fT > m_tGrp.tThreshold.fTMax) {
                setAlarm(key, rStatus.fT);//电池温度过高
                alarmCount++;
            } else {
                restoreAlarm(key);
            }

            key = getAlarmKey(portIndex, SENSOR_R, batIndex, ALARM_T_BATTERY_TOO_SMALL);
            if (rStatus.fT < m_tGrp.tThreshold.fTMin && rStatus.fT > ERROR_DATA_VALUE) {
                setAlarm(key, rStatus.fT);//电池温度过低
                alarmCount++;
            } else {
                restoreAlarm(key);
            }

            if (alarmCount == 0) {
                rStatus.alarmStatus = 0;
            } else {
                rStatus.alarmStatus = 1;
            }
        }
    }

    updateNorth(Res_Group_VoltUneven, batGroupVoltUneven, 0);
    updateNorth(Res_Group_ResistanceUneven, batGroupResistanceUneven, 0);

    //定时刷一次告警列表
    int timeCnt = GetSystemTimeCount();
    if (timeCnt < m_TimeCount || timeCnt - m_TimeCount > m_iFlashTimeout) {//判断时间是否到或者时间是否修改了
        m_TimeCount = timeCnt;
        updateAlarmTable();
    }
}

void XBatGroup::updateRAverage() {
    float R_sum = 0;
    int R_cnt = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (rStatus.fR > 0.000001) {
                R_sum += rStatus.fR;
                R_cnt++;
            }
        }
    }
    m_tGrp.tGroupStatus.fRAverage = R_sum / R_cnt;
    return;
}

void XBatGroup::updateVAverage() {
    float V_sum = 0;
    int R_cnt = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (rStatus.fV > 0.000001) {
                V_sum += rStatus.fV;
                R_cnt++;
            }
        }
    }
    int sensorAddr = m_tGrp.tGroupInfo.iV_Index;
    if (sensorAddr == 0) {
        m_tGrp.tGroupStatus.fV = V_sum;
    }

    updateNorth(Res_Group_V, m_tGrp.tGroupStatus.fV, 0);
    if (sensorAddr == 0) {
        m_tGrp.tGroupStatus.fVAverage = V_sum / R_cnt;
    } else {
        m_tGrp.tGroupStatus.fVAverage = m_tGrp.tGroupStatus.fV / R_cnt;
    }

    return;
}

float XBatGroup::calcRChangeRate(float R) {
    if (m_tGrp.tGroupInfo.fRBaseValue > 0 && R > 0.000001) {
        return fabs((R - m_tGrp.tGroupInfo.fRBaseValue) * 100 / m_tGrp.tGroupInfo.fRBaseValue);
    }
    return ERROR_DATA_VALUE;
}

float XBatGroup::calcREquilibrium(float R) {
    if (m_tGrp.tGroupStatus.fRAverage > 0 && R > 0.000001) {
        return R - m_tGrp.tGroupStatus.fRAverage;
    }
    return ERROR_DATA_VALUE;
}

float XBatGroup::calcVEquilibrium(float V) {
    if (V > 0.000001) {
        return V - m_tGrp.tGroupStatus.fVAverage;
    }
    return ERROR_DATA_VALUE;
}

void XBatGroup::updateAlarmTable() {
    std::vector <T_AlarmHistory> alarmsHistoryList;
    for (auto &iter : m_tGrp.mapAlarmList) {
        //先解析key
        T_AlarmHistory alarmHistory;
        parseAlarmKey(iter.first, alarmHistory.iGroupIndex, alarmHistory.iPortIndex, alarmHistory.iSensorType,
                      alarmHistory.iSensorIndex, alarmHistory.iAlarmType);
        //再解析内容
        std::vector<T_AlarmCache>::iterator acIter = iter.second.begin();
        for (; acIter != iter.second.end();) {
            alarmHistory.fAlarmValue = acIter->fAlarmValue;
            alarmHistory.iAlarmTime = acIter->iAlarmTime;
            alarmHistory.iRestoreTime = acIter->iRestoreTime;
            if (acIter->iRestoreTime > 0) {
                alarmsHistoryList.push_back(alarmHistory);
                m_pTableAlarming->Delete(alarmHistory);
                acIter = iter.second.erase(acIter);
            } else {
                //检查该告警的端口和模块编号是否存在于当前组中
                bool isFind = false;
                int iIndex = 0;
                if (alarmHistory.iPortIndex == 0 && alarmHistory.iSensorIndex == 0) {//组相关告警
                    isFind = true;
                }else if (alarmHistory.iSensorType == SENSOR_R) {//内阻模块相关告警
                    for (auto &iter : m_tGrp.mapPortR) {
                        if (iter.first != alarmHistory.iPortIndex) {
                            iIndex += iter.second.vctRStatus.size();
                            continue;
                        }
                        if (alarmHistory.iSensorIndex > iIndex && alarmHistory.iSensorIndex <= iIndex + iter.second.vctRStatus.size()) {
                            isFind = true;
                            break;
                        }
                    }
                } else if (alarmHistory.iSensorType == SENSOR_I){//电流模块相关告警
                    int sensorAddr = m_tGrp.tGroupInfo.iI_Index;
                    int sensorPort = m_tGrp.tGroupInfo.iIPortIndex;
                    for (int i = 0; i < 4; i++) {
                        int tIndex = (sensorAddr >> (i * 4)) & 0x0F;
                        if (tIndex != 0) {
                            int tPort = (sensorPort >> (i * 4)) & 0x0F;
                            if (tIndex == alarmHistory.iSensorIndex && tPort == alarmHistory.iPortIndex) {
                                isFind = true;
                                break;
                            }
                        }
                    }
                } else {//电压模块相关告警
                    int sensorAddr = m_tGrp.tGroupInfo.iV_Index;
                    int sensorPort = m_tGrp.tGroupInfo.iVPortIndex;
                    for (int i = 0; i < 4; i++) {
                        int tIndex = (sensorAddr >> (i * 4)) & 0x0F;
                        if (tIndex != 0) {
                            int tPort = (sensorPort >> (i * 4)) & 0x0F;
                            if (tIndex == alarmHistory.iSensorIndex && tPort == alarmHistory.iPortIndex) {
                                isFind = true;
                                break;
                            }
                        }
                    }
                }

                if (isFind) {
                    alarmHistory.iRestoreTime = 0;
                    m_pTableAlarming->Set(alarmHistory);
                    ++acIter;
                } else {
                    m_pTableAlarming->Delete(alarmHistory);
                    acIter = iter.second.erase(acIter);
                }
            }
        }
    }
    m_pTableAlarmHistory->SetList(alarmsHistoryList);
}

int XBatGroup::getAlarmKey(int portIndex, int sensorType, int sensorIndex, int alarmType) {
    return (m_iGroupIndex << 24) | (portIndex << 20) | (sensorType << 16) | (sensorIndex << 8) | alarmType;
}

void XBatGroup::parseAlarmKey(int key, int &groupIndex, int &portIndex, int &sensorType, int &sensorIndex, int &alarmType) {
    groupIndex = (key & 0xFF000000) >> 24;
    portIndex = (key & 0x00F00000) >> 20;
    sensorType = (key & 0x000F0000) >> 16;
    sensorIndex = (key & 0x0000FF00) >> 8;
    alarmType = (key & 0x000000FF);
}

void XBatGroup::SetFlashTimeout(int timeout, int periodOnDischargeTime, int iPeriodOnOtherTime) {
    if (timeout > 0) {
        m_iFlashTimeout = timeout;
    }
    if (periodOnDischargeTime > 0) {
        m_iPeriodOnDischargeTime = periodOnDischargeTime;
    }
    if (iPeriodOnOtherTime > 0) {
        m_iPeriodOnOtherTime = iPeriodOnOtherTime;
    }
}

void XBatGroup::updateNorth(E_RESOURCE_BAT_TYPE batType, float value, int batIndex) {
    string resource_id = getResourceId(batType, batIndex);
    char buf[30];
    memset(buf, 0, sizeof(char) * 30);
    switch (batType) {
        case Res_Single_BAT_R:
        case Res_Single_BAT_V:
        case Res_Single_BAT_T:
        case Res_Group_V:
        case Res_Group_I:
            sprintf(buf, "%.2f", value);
            break;
        case Res_Group_Capacity:
            sprintf(buf, "%.1f", value);
            break;
        default:
        {
            int temp = value;
            sprintf(buf, "%d", temp);
            break;
        }
    }

    string buf_s = buf;
    m_pNorService->UpdateValue(resource_id, buf_s);
}

//返回各个测点对应的resource id
string XBatGroup::getResourceId(E_RESOURCE_BAT_TYPE batType, int batIndex) {
    if (batType >= Res_Single_BAT_V && batType <= Res_Single_BAT_T) {
        return to_string(m_iGroupIndex + 1) + "_" + to_string(batType) + "_" + to_string(batIndex);
    } else {
        return to_string(m_iGroupIndex + 1) + "_" + to_string(batType) + "_0";
    }
}

//更新剩余电量和剩余时间
void XBatGroup::UpdateRemainVolume() {
    int batIndex = 1;
    string error;
    if (m_socParam == nullptr || !m_socParam->GetParseResult(error)) {
        updateNorth( Res_Group_Capacity,  -9999, 0);
        updateNorth( Res_Group_RemainingTime,  -9999, 0);
        return;
    }
    //计算截止电压系数，每节电池由多节2V小电池组成
    int vParam = m_tGrp.tGroupInfo.fVStd / 2;
    //获取负载电流，没有电流则用填写的负载电流
    float load_i;
    if (m_tGrp.tGroupStatus.fI != ERROR_DATA_VALUE && m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
        load_i = fabs(m_tGrp.tGroupStatus.fI);
    } else {
        load_i = m_tGrp.tGroupInfo.fIStd;
    }
    float stopV = m_socParam->GetStopV(load_i) * vParam;

    int iRemainTime = -1;
    int iRemainVolume = -1;
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            switch (m_tGrp.tGroupStatus.eChargeStatus) {
                case BAT_STATUS_DISCHARGE: {
                    int dTime = m_tGrp.tGroupStatus.iDischargeTime;
                    float fVolume = m_tGrp.tGroupStatus.iDischargeVolume;
                    int iAllDischargeTime = rStatus.iAllDischargeTime * 60;
                    if (iAllDischargeTime > 0 && dTime < iAllDischargeTime) {
                        rStatus.iRemainDischargeTime = (iAllDischargeTime - dTime)/60;
                    } else {
                        rStatus.iRemainDischargeTime = 0;
                    }

                    //电池模块已经放电达到截止电压，将放电时间和放电容量保存到数据库，存为下一次的总放电时间和总放电容量
                    if (rStatus.fV > 0 && rStatus.fV <= stopV) {
                        m_pTableRModInfo->SetDischargeInfo(m_iGroupIndex, batIndex, fVolume/3600, dTime/60);
                    }

                    //更新当前剩余放电容量
                    if (rStatus.fAllVolume == 0) {//总容量为0，则剩余容量为100
                        rStatus.iRemainVolume = 100;
                    } else if (fVolume >= rStatus.fAllVolume*3600 || (rStatus.fV > 0 && rStatus.fV <= stopV)) {
                        rStatus.iRemainVolume = 0;
                    } else {
                        int batRV = 100 * (rStatus.fAllVolume*3600 - fVolume) / (rStatus.fAllVolume * 3600);
                        rStatus.iRemainVolume = batRV >= 100 ? 99 : batRV;
                    }

                    if (iRemainVolume < 0 || iRemainVolume > rStatus.iRemainVolume) {
                        iRemainVolume = rStatus.iRemainVolume;
                    }

                    if (rStatus.iRemainDischargeTime == 0) {
                        if (rStatus.iRemainVolume == 0) {//剩余容量和剩余时间同时为0，才将组剩余时间置为0
                            iRemainTime = rStatus.iRemainDischargeTime;
                        }
                    } else if (iRemainTime < 0 || iRemainTime > rStatus.iRemainDischargeTime) {
                        iRemainTime = rStatus.iRemainDischargeTime;
                    }

                    break;
                }
                case BAT_STATUS_CHARGE_JC:
                    if (m_tGrp.tGroupStatus.fI > ERROR_DATA_VALUE+1) {
                        rStatus.iRemainVolume = 99;
                        m_tGrp.tGroupStatus.iRemainVolume = 99;
                    } else {
                        rStatus.iRemainVolume = ERROR_DATA_VALUE;
                        m_tGrp.tGroupStatus.iRemainVolume = ERROR_DATA_VALUE;
                    }
                    break;
                case BAT_STATUS_CHARGE_FC:
                    if (m_tGrp.tGroupStatus.fI > ERROR_DATA_VALUE+1) {
                        rStatus.iRemainVolume = 99;
                        m_tGrp.tGroupStatus.iRemainVolume = 99;
                    } else {
                        rStatus.iRemainVolume = ERROR_DATA_VALUE;
                        m_tGrp.tGroupStatus.iRemainVolume = ERROR_DATA_VALUE;
                    }
                    break;
            }

            batIndex++;
        }
    }
    if (iRemainVolume >= 0) {
        m_tGrp.tGroupStatus.iRemainVolume = iRemainVolume;
    }
    if (iRemainTime >= 0 ) {
        m_tGrp.tGroupStatus.iRemainTime = iRemainTime;
    }

    BatManager::Inst()->GetRemainingTime();
    BatManager::Inst()->GetXbatCapacity();
    updateNorth( Res_Group_Capacity,  m_tGrp.tGroupStatus.iRemainVolume, 0);
    if (m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
        if (m_tGrp.tGroupStatus.iRemainTime >= 0) {
            updateNorth( Res_Group_RemainingTime,  m_tGrp.tGroupStatus.iRemainTime, 0);
        } else {
            updateNorth( Res_Group_RemainingTime,  -9999, 0);
        }
    } else {
        updateNorth( Res_Group_RemainingTime,  -9999, 0);
    }

}

//计算所有蓄电池总放电容量及总放电时间
void XBatGroup::GetBatAllVolumeAndTime() {
    string error;
    if (m_socParam == nullptr || !m_socParam->GetParseResult(error)) {
        //没导入参数，不进行容量和时间计算
        for (auto &iter : m_tGrp.mapPortR) {
            T_PortR &portR = iter.second;
            for (T_RStatus &rStatus : portR.vctRStatus) {
                rStatus.fAllVolume = m_tGrp.tGroupInfo.fVolStd;//毫安/时
                rStatus.iAllDischargeTime = ERROR_DATA_VALUE;
                rStatus.iRemainDischargeTime = ERROR_DATA_VALUE;
                rStatus.iSOH = ERROR_DATA_VALUE;
                rStatus.iRemainVolume = ERROR_DATA_VALUE;
            }
        }
        return;
    }

    //计算截止电压系数，每节电池由多节2V小电池组成
    int vParam = m_tGrp.tGroupInfo.fVStd / 2;
    //获取负载电流，没有电流则用填写的负载电流
    float load_i;
    if (m_tGrp.tGroupStatus.fI > ERROR_DATA_VALUE && m_tGrp.tGroupStatus.eChargeStatus == BAT_STATUS_DISCHARGE) {
        load_i = fabs(m_tGrp.tGroupStatus.fI);
    } else {
        load_i = m_tGrp.tGroupInfo.fIStd;
    }

    int batIndex = 1;
    int iRemainTime = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            rStatus.iAllDischargeTime = ERROR_DATA_VALUE;
            m_pTableRModInfo->GetDischargeInfo(m_iGroupIndex, batIndex, rStatus.fAllVolume, rStatus.iAllDischargeTime);
            if (rStatus.iAllDischargeTime <= 0) {//没有完全放电记录，使用导入数据进行计算
                rStatus.iAllDischargeTime = m_socParam->GetDischargeTime();
            }

            if (rStatus.fT <= ERROR_DATA_VALUE+1) {
                continue;
            }
            float fVol = m_socParam->CountAllVol(m_tGrp.tGroupInfo.fVolStd, load_i, rStatus.fT);
            if (rStatus.fAllVolume <= 0.00001) {
                rStatus.fAllVolume = fVol;
            }
            if (rStatus.iAllDischargeTime <= 0) {
                rStatus.iAllDischargeTime = (rStatus.fAllVolume / load_i) * 60 * 0.95f;
            }

            if (iRemainTime <= 0 || (iRemainTime > rStatus.iAllDischargeTime && rStatus.iAllDischargeTime >= 0)) {
                iRemainTime = rStatus.iAllDischargeTime;
            }

            if (fVol > 0) {
                rStatus.iSOH = 100 * rStatus.fAllVolume / fVol;
                if (rStatus.iSOH > 100) {
                    rStatus.iSOH = 100;
                }
            } else {
                rStatus.iSOH = 100;
            }
            batIndex++;
        }
    }
    m_tGrp.tGroupStatus.iRemainTime = iRemainTime > 0 ? iRemainTime : ERROR_DATA_VALUE;

    do {
        string path = "/xbrother/data/group" + to_string(m_iGroupIndex) + ".tmp";
        string reStr = "";

        if (!ReadFile(path, reStr)) {
            break;
        }

        if (reStr == "") {
            break;
        }

        size_t post = reStr.find("_");
        if (post == string::npos) {
            break;
        }

        string vStr = reStr.substr(0, post);
        string tStr = reStr.substr(post+1, reStr.size() - post - 1);
        m_tGrp.tGroupStatus.iDischargeVolume = DecStringToInt(vStr);
        m_tGrp.tGroupStatus.iDischargeTime = DecStringToInt(tStr);
        return;
    } while (false);

    m_tGrp.tGroupStatus.iDischargeVolume = 0;
    m_tGrp.tGroupStatus.iDischargeTime = 0;
    //上次放电为非完全放电，则计算放电容量并加上标准放电记录的剩余电压差部分放电容量（未实现）
}

E_R_TEST_STATUS XBatGroup::GetStatus() {
    return m_eStatus;
}

void XBatGroup::SetStatus(E_R_TEST_STATUS eStatus) {
    m_eStatus = eStatus;
}

void XBatGroup::UpdateVandT() {
    if (m_socParam == nullptr) {
        string fileName = "Group_" + to_string(m_iGroupIndex) + ".xlsx";
        string fpath = SOC_FILE_PATH;
        fpath += "/" + fileName;
        m_socParam = new SocParamAnalysis(fpath);
    }
    autoMeasureVandT();//采集一次温度数据用于计算
    GetBatAllVolumeAndTime();
    UpdateRemainVolume();
}

bool XBatGroup::GetWorkingStatus() {
    if (!m_tGrp.tGroupStatus.bWorking) {
        //电流或者组电压模块采集失败
        return false;
    }
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (!rStatus.bWorking) {
                return false;
            }
        }
    }
    return true;
}

void XBatGroup::GetLastRFromDataBase() {
    int batIndex = 1;
    float R_sum = 0;
    int R_cnt = 0;
    for (auto &iter : m_tGrp.mapPortR) {
        T_PortR &portR = iter.second;
        for (T_RStatus &rStatus : portR.vctRStatus) {
            if (!m_HistoryThread.bRun) {
                return;
            }
            m_pTableRModInfo->GetRByGroupAndIndex(m_iGroupIndex, batIndex, rStatus.fR);
            updateNorth(Res_Single_BAT_R, rStatus.fR, batIndex);
            batIndex++;
            if (rStatus.fR > 0.000001) {
                R_sum += rStatus.fR;
                R_cnt++;
            }
            if (R_cnt > 0) {
                m_tGrp.tGroupStatus.fRAverage = R_sum / R_cnt;
            }
        }
    }
}

void XBatGroup::delRModInfoFromDb() {
    m_pTableRModInfo->DelByGroup(m_iGroupIndex);
}