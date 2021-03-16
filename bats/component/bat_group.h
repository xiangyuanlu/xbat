#ifndef BAT_GROUP_H
#define BAT_GROUP_H

#include "../common/typedef.h"
#include "../common/crc.h"
#include "xbus/ttys.h"
#include "../bat_define.h"
#include "../../north_server/north_service.h"
#include "../../web_server/component/soc_param.h"

//组采集参数 数据结构
struct T_ThreadStatus {
    bool bRun;//线程是否运行状态
    bool bFinishFlag;//线程结束标识
    bool m_bPause;//线程是否暂停
    bool m_bPauseFlag;//线程暂停状态
    void set(bool bR, bool bF, bool bP, bool bPF){
        bRun = bR;
        bFinishFlag = bF;
        m_bPause = bP;
        m_bPauseFlag = bPF;
    }
};

/*-----------------------------电池组 管理单元---------------------------------*/
class XBatGroup {
public:
    XBatGroup(int grpIdx);
    ~XBatGroup();

public:
    void SetFlashTimeout(int timeout, int periodOnDischargeTime, int iPeriodOnOtherTime);
    //阈值 接口，获取阈值，直接调用数据库GetList接口从数据库直接获取即可
    bool SetThreshold(const T_Threshold &threshold);
    bool GetThreshold(T_Threshold &threshold, bool bReadFromDb= false);

    //组信息 接口, 基本信息, 直接调用数据库GetList接口从数据库获取即可
    bool GetGroupInfo(T_GroupInfo &groupInfo);
    bool SetGroupInfo(const T_GroupInfo &groupInfo);

    //组管理下的端口信息 接口
    int GetPortCombineType();//获取端口组合类型
    bool GetRIndexList(int portIdx, std::vector<int>& vctR);//获取组下对应端口号及模块类型的模块地址
    bool GetIIndexList(int portIdx, std::vector<int>& vctI);//获取组下对应端口号及模块类型的模块地址
    bool GetVIndexList(int portIdx, std::vector<int>& vctI);//获取组下对应端口号组电压
    void GetPortList(std::vector<int>& vctPort);//获取端口列表
    bool ContainPort(int port);
    bool SetRInfoList(int portIdx, int R_start, int R_size);
    bool GetRInfoStartAndSize(int portIdx, int &start, int &size);//获取内阻起始和大小
    bool GetRInfoList(int portIdx, std::vector<T_RInfo> &vctRInfo);//获取端口状态列表
    bool SetRInfoList(int portIdx, const std::vector<T_RInfo> &vctRInfo);//更改端口下内阻列表状态
    bool GetRStatusList(std::vector<T_RStatus> &vctRStatus, S_Page &page, int &total);//获取内阻状态列表
    bool GetRStatusByBatIndex(int portIdx, int batIndex, T_RStatus &rStatus);//获取单个内阻状态
    bool GetRStatusByBatIndex(int batIndex, T_RStatus &rStatus);
    bool GetIInfoList(int portIdx, std::vector<T_IInfo> &vctIInfo);//获取端口状态列表
    bool SetIInfo(int portIdx, int iIndex);//更改端口下电流模块状态，一个组只会修改一个电流模块

    //组状态 接口, 获取组下的各个传感器的值
    bool GetGroupStatus(T_GroupStatus &grpStatus);
    //获取实时告警数据
    bool GetAlarmList(std::vector<T_AlarmHistory> &vctAlarm);
    bool GetHistoryAlarmList(std::vector<T_AlarmHistory> &vctAlarm, int start_time, int end_time, int groupIndex, S_Page &page);
    bool DelAlarmList(int grpIndex);

    //获取组下的端口号集合、电阻模块数、电流模块数
    void GetRICnt(int &R_cnt, int &I_cnt);
    int GetRCntByPort(int portIdx);

    //若无电流模块，返回-1
    void SetChargeStatus();
    E_CHARGE_STATUS GetChargeStatus();

    //测试周期 接口
    bool GetGroupParam(T_GroupParam &RParam);
    bool SetRParam(const T_GroupParam &RParam,bool bSetDefault= false);
    bool SetOtherParam(const T_GroupParam &otherParam);

    //校准 接口, 电阻 / 电压 / 温度 / 电流/电流二次校准 / 恢复出厂设置
    float CaliR(int portIdx, int rIdx, E_R_TEST_TYPE type, float caliValue);
    float RestoreR(int portIdx, int rIdx);
    float CaliI(int portIdx, int iIdx, E_I_TEST_TYPE type, float caliValue);
    float RestoreI(int portIdx, int iIdx);
    float CaliV(int portIdx, int iIdx, E_I_TEST_TYPE type, float caliValue);
    float RestoreV(int portIdx, int iIdx);
    void CaliAllStop();

    //采集单个模块接口, 电阻 / 电压 / 温度 / 电流，此处不使用Get，而是使用Measure，特指跟硬件交互，而不是跟内存交互
    bool MeasureVandT(int portIdx, int rIdx, float &V, float &T);
    float MeasureV(int portIdx, int rIdx);
    float MeasureT(int portIdx, int rIdx);
    bool MeasureR(int portIdx, int rIdx, float &R, string &errMsg);
    float MeasureAllR();
    bool MeasureVandT();
    float MeasureI(int port, int index);
    float MeasureGV();

    //采集线程管理
    void MeasureThreadStop();
    void MeasureThreadPause();
    void MeasureThreadRestart();
    void MeasureThreadProcess();
    void AlarmThreadProcess();
    void HistoryDataThreadProcess();

    E_R_TEST_STATUS GetStatus();
    void SetStatus(E_R_TEST_STATUS eStatus);

	//获取组的工作状态, 是否出现传感器模块通信异常
    bool GetWorkingStatus();
    void delRModInfoFromDb();

    bool GetSocFileStatus() { string error; return m_socParam != nullptr && m_socParam->GetParseResult(error);};
private:
    void init();

    //自动采集接口 VandT / R / I，实现采集的高度封装
    bool autoMeasureVandT();
    bool autoMeasureR();
    bool autoMeasureI();

    //整理测量结果，汇总计算
    void updateAlarmCache();//整理电压和电流
    void setAlarmLigth();//设置模块告警灯
    void updateAlarmTable();
    void updateRAverage();
    void updateVAverage();
    void setAlarm(int key, float alarmValue);
    void restoreAlarm(int key);

    void UpdateRemainVolume();
    void GetBatAllVolumeAndTime();
    void UpdateVandT();
    void GetLastRFromDataBase();

    int getRNextTime(); // 获取采集内阻的下一时刻
    void increaseRNextDay(bool bManual); // 采集内阻的下一时刻，自动加上一个周期
    void deletePort(int portIdx);

    //计算告警
    float calcRChangeRate(float R);
    float calcREquilibrium(float R);
    float calcVEquilibrium(float V);
    int getAlarmKey(int portIndex, int sensorType, int sensorIndex, int alarmType);
    void parseAlarmKey(int key, int &groupIndex, int &portIndex, int &sensorType, int &sensorIndex, int &alarmType);

    string getResourceId(E_RESOURCE_BAT_TYPE batType, int batIndex = 0);
    void updateNorth(E_RESOURCE_BAT_TYPE batType, float value, int batIndex = 0);

private:
    int m_iGroupIndex;
    T_Group m_tGrp;
    T_ThreadStatus m_MeasureThread;
    T_ThreadStatus m_HistoryThread;
    T_ThreadStatus m_AlarmThread;
    bool m_bCaliStop;
    XBatDb *m_dbConfig;
    XBatDb *m_dbData;
    int m_iFlashTimeout;
    int m_iPeriodOnDischargeTime;
    int m_iPeriodOnOtherTime;
    int m_TimeCount;
    SocParamAnalysis *m_socParam;
    E_R_TEST_STATUS m_eStatus;//每个组也需要单独的状态，手动测试状态值需要

    TableAlarmHistory *m_pTableAlarmHistory;
    TableAlarmingInfo *m_pTableAlarming;
    TableGroupInfo *m_pTableGroupInfo;
    TableGroupParam *m_pTableGroupParam;
    TableThreshold *m_pTableThreshold;
    TableRModInfo *m_pTableRModInfo;

    NorthService *m_pNorService;
};


#endif //XBUS_GROUP_H