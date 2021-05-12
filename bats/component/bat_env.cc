#include <thread>
#include <unistd.h>
#include <stdlib.h>
#include <fcntl.h>
#include "bat_env.h"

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
    m_dataDB = XBatDb::Inst(DB_DATA);
    m_pTableAlarmHistory = dynamic_cast<TableAlarmHistory *>(m_dataDB->GetTable(TABLE_AlarmHistory));
    m_tEnvStatus.fT1 = ERROR_DATA_VALUE;
    m_tEnvStatus.fT2 = ERROR_DATA_VALUE;
}

bool XBatEnv::GetEnvThreshold(T_ThresholdEnv &thresholdEnv, bool bReadFromDb) {
    return true;
}

bool XBatEnv::SetEnvThreshold(T_ThresholdEnv thresholdEnv) {

    return true;
}

bool XBatEnv::GetEnvStatus(T_EnvStatus &env) {
    env = m_tEnvStatus;
    return true;
}

//采集温湿度计
void XBatEnv::AutoMeasure() {

}

void XBatEnv::MeasureThreadProcess() {
    Errorf("XBatEnv threadStop");
}

//整理测量结果
void XBatEnv::updateAlarmCache() {

}

/*--------------------------------获取告警列表-----------------------------------------------*/
bool XBatEnv::GetAlarmList(std::vector <T_AlarmHistory> &vctAlarm) {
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

}

void XBatEnv::SetAlarmState(bool status) {

}

void XBatEnv::SetFlashTimeout(int iFlashTimeout) {
    m_iFlashTimeout = iFlashTimeout;
}

void XBatEnv::updateNorth(E_RESOURCE_XBM_TYPE xbmType, float value) {

}

void XBatEnv::gpioSet(int num, const char *valTxt) {

}

int XBatEnv::gpioGet(int num) {

    return -1;
}


