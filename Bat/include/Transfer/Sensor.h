#pragma once

#include <Transfer/Transaction.h>
#include <Transfer/Request.h>
#include <map>
#include <list>
#include <atomic>

using namespace Xbat::Transfer;
namespace Xbat {

enum SensorSleepStatus { SENSOR_AWAKEN, SENSOR_SLEEP };

namespace Transfer {

class Xbus;

class Sensor{
    friend class Xbus;
public:
    Sensor(int port, int addr);

    ~Sensor();

    int GetGroup();
    void AddTrans(int group, weak_ptr<Transaction> trans);

    int Measure(int cmd, int time, int& value, bool isAsync);
    int MeasureV(bool isAsync = false);
    int MeasureT(bool isAsync = false);
    int MeasureR(bool isAsync = false);
    int MeasureRCal(bool isAsync = false);
    int MeasureI(bool isAsync = false);
    int MeasureGV(bool isAsync = false);
    int MeasureVandT();

    int SetBaudrate(int baudrate);
    int SetAlarm(char cmd, bool isCheckResp = true);
    int SetAlarmSync(char cmd, bool isCheckResp = true);
    int Upgrade(char cmd);
    int GetVersion();
    int SetSensorRange(float range);

    int Cali(int cmd, int caliPoint, float factor);
    int CaliV(float value, bool isRestore = true);
    int CaliT(float value, bool isRestore = true);
    int CaliR(float value, bool isRestore = true);
    int CaliI(int type, float value);
    int CaliGV(int type, float value);

    //恢复出厂设置
    int Restore(char cmd);
    int RestoreR();
    int RestoreI();
    int RestoreGV();

    int SetSleepStatus(SensorSleepStatus status);
    int SetSleepStatusSync(SensorSleepStatus status);
    int GetSleepStatus();

    int GetLastMsTime();
    int GetLastMsRTime();

    float GetValueV();
    float GetValueT();
    float GetValueI();
    float GetValueR();
    float GetValueGV();
    float GetValueTCR();    //get value T change rate

    tuple<int, int> GetAlarmStatus();
    int UpdateAlarmLigthTime();

    int GetOnlineStatus();
    int GetRTestRet();
    void InitBatData(float v, float t, float r, float tr);

protected:
    int DO();
    int Invalidate();

private:
    shared_ptr<Xbus> GetXbus();

private:
    int port_;
    int group_;
    int addr_;
    weak_ptr<Xbus> xbus_;

    std::mutex lstMtx_;
    std::map<int, weak_ptr<Transaction>> lstTrans_;

    int vValue_;//电压值
    int rValue_;//内阻值
    int tValue_;//温度值
    int iValue_;//电流值
    int gvValue_;//组电压值
    int tChangeRate_;//温度变化率
    int lastMeasureTime_;
    int lastMeasureRTime_;

    int alarmLigthStatus_;//-1:初始值 0：灭  1：亮
    int alarmLigthTime_;

    int errorCount_;
    int rTestRet_;
    std::atomic<bool> updateData_;
    int vMeasureValue_;//电压值
    int tMeasureValue_;//温度值

};
}
}