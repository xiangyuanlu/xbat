#ifndef XBUS_PORT_H
#define XBUS_PORT_H

#include "../common/typedef.h"
#include "../common/crc.h"
#include "ttys.h"
#include "gpio.h"
#include "xbus_pack.h"
#include "../../db/db.h"
class XBusPort : public TtyS, public Gpio{
public:
    static XBusPort *Inst(int port_index) {
        if (port_index >= XBUS_MAX_COM_NUM) {
            return nullptr;
        }
        if (m_pInst[port_index] != nullptr) {
            return m_pInst[port_index];
        }
        int baudrate = 1200;
        int version = 2;
        TableXbusInfo *pTableXbusInfo = dynamic_cast<TableXbusInfo *>(XBatDb::Inst(DB_CONFIG)->GetTable(TABLE_XbusInfo));
        T_XbusInfo t_xbusInfo;
        if (pTableXbusInfo->Get(t_xbusInfo) == true) {
            baudrate = t_xbusInfo.xbusBaudrate[port_index];
            if (t_xbusInfo.model.length() == 1) {
                version = atoi(t_xbusInfo.model.c_str());
            }
        }
        m_pInst[port_index] = new XBusPort(port_index, baudrate, version);
        return m_pInst[port_index];
    }

public:
    bool AutoAddressing();
    void GetRICnt(int &R_cnt, int &I_cnt, int &V_cnt);
    E_PORT_ADDRESS_STATUS GetAddressStatus();
    E_PORT_STATUS GetPortStatus();


    //修改电池组的内阻选择列表
    bool SetRInfoList(int group_index, int R_start, int R_size, int status);
    //获取当前端口的内阻信息列表
    bool GetRInfoList(std::vector<T_RInfo> &vctRInfo);
    //组初始化时候需要调用该接口
    bool GetRInfoListByGroup(int groupIndex, std::vector<T_RInfo> &vctRInfo);
    //用于删除组下端口
    bool ResetRInfoListByGroup(int group_index);

    //用于修改组电流模块信息使用
    bool SetIStatus(int I_index, int group, int status);
    //用于更改组信息时，根据端口号，提供电流模块列表
    bool GetIInfoList(std::vector<T_IInfo> &vctIInfo);
    bool GetVInfoList(std::vector<T_IInfo> &vctVInfo);
    bool GetIInfoListByGroup(int group_index, std::vector<T_IInfo> &vctIInfo);
    //设置电流量程
    bool SetIRange(int I_index, float range);
    bool SetVRange(int I_index, float range);
    //手动采集接口
    float MeasureV(int R_index);
    float MeasureR(int R_index);
    float MeasureT(int R_index);
    float MeasureRCal(int R_index);
    bool MeasureVandT(int R_index, float &V, float &T);

    float MeasureI(int I_index);
    float MeasureGV(int I_index);
    bool ISensorRange(int I_index, float current);

    bool CaliRSensorRestoreV(int R_index);
    bool CaliRSensorRestoreT(int R_index);
    bool CaliRSensorRestoreR(int R_index);
    bool CaliRSensorRestoreAll(int R_index, float &ret_value);
    bool CaliRSensor(int R_index, E_R_TEST_TYPE test_type, float cali_value, float &ret_value);
    bool CaliISensorRestore(int I_index, float &ret_value);
    bool CaliISensor(int I_index, E_I_TEST_TYPE test_type, float cali_value, float &ret_value);

    bool CaliVSensorRestore(int I_index, float &ret_value);
    bool CaliVSensor(int I_index, E_I_TEST_TYPE test_type, float cali_value, float &ret_value);

    bool SetAlarm(int sensor_index, E_XBUSPROTOCOL cmdCode);
    bool ClearAlarm();
    bool ClearAlarm(int index);

    int GetPortBaudrate();
    bool SetPortBaudrate(int baudrate, list<string> &errList, int addr = 0);
    void SetModeVersion(int version) { m_ModeVersion = version; } ;
    bool GetAlarmList(std::vector<T_AlarmHistory> &vctAlarm);

    bool SetModIndex(int type, int index ,int baudrate = 0);
    void refreshPortState(int FlashTimeout);

    int MeasureVersion(int index, int type);
    int UpgradeMode(int addr, int type);
private:
    static XBusPort *m_pInst[XBUS_MAX_COM_NUM];
    XBusPort(int port_index, int baudrate, int version);
    ~XBusPort();

    int getAlarmKey();
    void updateAlarmTable();
    E_PORT_ADDRESS_STATUS m_ePortAddrStatus;
    E_PORT_STATUS m_ePortStatus;

private:
    void readFromTable();
    void initSensorStatus();

private:
    int m_iPortIndex;
    T_PortInfo m_tPort;
    int m_iRCnt;
    int m_iICnt;
    int m_iVCnt;
    XBatDb *m_db;
    int m_ModeVersion;//模块协议版本//0:V2.0, 1:V2.1, 2:V2.2, 3:V3.0

    //由于涉及自动编址，因此对port表数据库的操作放在该模块内
    TablePortRInfo *m_pTablePortRInfo;
    TablePortIInfo *m_pTablePortIInfo;
    TableAlarmHistory *m_pTableAlarmHistory;

    int m_R_ErrorCount;//内阻模块采集失败计数，当计算达到内阻模块数量两倍时判断为端口通讯故障
    map<int, std::vector<T_AlarmCache>> m_mapAlarmList;//端口通讯故障告警
    int m_TimeCount;
};



#endif //XBUS_PORT_H