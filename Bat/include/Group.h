#pragma once

#include <Battery.h>
#include <ConfigGroup.h>
#include <ConfigSOC.h>
#include <xshm.h>

#include <list>
#include <tuple>
#include <Capacity/Common.h>

namespace Xbat {

class GroupLimit{
public:
  float v_min = Xbat::Capacity::FLOAT_MAX;
  float v_max = Xbat::Capacity::FLOAT_MIN;
  float v_level = Xbat::Capacity::FLOAT_MIN;
  float t_min = Xbat::Capacity::FLOAT_MAX;
  float t_max = Xbat::Capacity::FLOAT_MIN;
  float t_level = Xbat::Capacity::FLOAT_MIN;
  float r_rate_max = Xbat::Capacity::FLOAT_MIN;
  float r_max = Xbat::Capacity::FLOAT_MIN;
  float r_min = Xbat::Capacity::FLOAT_MAX;
  int v_max_index = -9999;
  int v_min_index = -9999;
  int t_max_index = -9999;
  int t_min_index = -9999;
  int r_max_index = -9999;
  int r_min_index = -9999;
  int v_avg_diff_mv = -9999;
  int v_range_mv = -9999;
};

// enum ChargeStatus { GROUP_CHARGE, GROUP_DISCHARGE, GROUP_FULLCHARGE , GROUP_OFFLINE, GROUP_R_TEST, CAP_CHECK, CAP_DISCHARGE, CAP_WAIT_CHARGE, CAP_CHARGE};

// enum ChargeStatus { GROUP_CHARGE, GROUP_DISCHARGE, GROUP_FULLCHARGE };
const int SNAPSHORT_SIZE_GROUP = 12 * 1024;
class Group : public Transfer::Transaction {
 public:
  Group(int index);

  ~Group();

  json GetInfo(bool detail = false);  //获取组信息，包含模块配置、型号、量程等
  json GetParam();                    //获取采集参数信息，包含采集周期、充放电阀值等
  void GetThreshold(string &threshold, json *js = nullptr);  //获取告警阀值信息

  json GetData();  //获取概要数据信息

  //获取组相关数据（内阻模块数量，组电流，组电压，充放电状态，剩余容量，剩余时间）
  tuple<int, float, float, int, int, int> GetGroupData();

  //充电电流过高、放电电流过高、电压不均、内阻不均
  tuple<int, int, int, int, int, int> GetAlarmData();
  int GetGroupAlarmStatus();
  int GetCurrentSensorAlarmStatus();
  int GetVoltageSensorAlarmStatus();

  //单体电压/温度/内阻极值编号和组内电压差值
  tuple<int, int, int, int, int, int, int, int> GetGroupLimitData();

  json GetBatDataDetail(int num, int size, int addr = 0, bool r_only = false);  //获取详细数据信息

  int GetRCollectStatus() { return collectRStatus_; };  //获取内阻测试状态

  shared_ptr<Battery> GetBattery(int index);  //获取指定内阻模块对象
  int GetBatteryIndex(int port, int addr);  //获取指定端口和地址码的内阻模块对象在该组中的编号

  int SetParam(int r_cycle, int r_time);  //设置内阻采集周期和时间
  int SetParam(float c_cur, float dc_cur, int c_cycle, int fc_cycle, int dc_cycle,
               int try_cnt);  //设置充放电采集周期和判断阀值
  tuple<int, int> GetRCollectParam();

  int SetThreshold(Config::GroupThreshold &threshold);  //设置告警阀值
  int DelThreshold();

  void Start();

  void Stop();

  bool ContainPort(int port);  //判断是否有属于指定端口的传感器

  int MeasureAllR(int isAuto, string &errMsg, const bool web=0, const string &lg="zh-CN");  //全部内阻测试 isAuto:1手动测试  2:自动测试

  void HistoryLoop();     //线程：存储历史数据，计算剩余容量、时间等
  void AverageCalLoop();  //线程：计算均值和组电池、电压等

  tuple<int, int, int> GetCollectionParam();  //获取采集时间，给传感器判断是否需要采集

  int Invalidate(int mod) override;

  void SaveAllBatRValue();

  void SetSleepConfig(SensorSleepStatus status) {sleepStatus_ = status;}; // 修改休眠配置状态，控制采集线程的启停
  int GetStartBat();
  void SetStartBat(int batIdx);
  float GetStdV();
  int GetBatsSize();
  int GetGroupIndex();

  //获取组相关数据（标准容量，组电流，组电压，单体最低电压，单体最高温度, 平均电压,平均温度,内阻变化率最大值）
  tuple<float, float, float, float, float, float, float,float, float, float> GetDataForCapCheck();
  Xbat::Config::GroupInfo GetGroupInfo(){return groupInfo_;};
  Xbat::Config::GroupParam GetGroupParam(){return groupParam_;};
  void CollectLimit();
  int GetGroupChargeStatus();
  void SetGroupIAndSwitch(bool sw, float iv);

  float CaliAi(int type, float value);    //对AI电流进行校准,返回校准后的测量值.
  tuple<float, float> GetAiCaliParam();
  float GetGroupILoad();
  float GetCapVol(float i_load, float temp);  //根据电流和温度,计算电池的总容量

 private:
  void InitTelemetry();
  void AddTelemetry(string pid, string id, string name, string vtype, string unit,
                  function<shared_ptr<Metric>()> getter);
  void AddTelemetry(string pid, string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter, function<int(string)> setter);
  void CalGroupI();
  void CalGroupV();
  void CalAverage(bool allCal);
  bool CalNextMesTime();
  void CheckAlarmByThreshold();

  shared_ptr<Sensor> GetSensor(int port, int addr);  //获取传感器对象

  void GetBatAllVolumeAndTime();  //计算所有蓄电池总放电容量及总放电时间
  void UpdateRemainVolume();      //更新剩余电量和剩余时间
  void UpdateBatSohAfterDischarge();  //放电结束后计算一次 SOH

  void InitShm();
  void RefreshShm();
  void ReadShm();

  bool groupRun_;       //组运行状态
  int RunThreadNum_;    //运行线程数
  int groupIndex_;      //组编号
  int collectTime_;     //采集时间
                        //    int collectRtime_;//手动采集内阻时间
  int collectRStatus_;  //内阻状态（0-未测试，1-手动测试，2-自动测试）
  SensorSleepStatus sleepStatus_;     //休眠状态 0:激活 1:唤醒

  int remainVolume_;          //剩余放电容量
  int remainTime_;            //剩余放电时间
  uint32_t dischargeVolume_;  //已放电容量
  uint32_t dischargeTime_;    //已放电时间
  long chargeUpdateTime_;     //上次充电剩余容量更新时间

  float groupIValue_;          //组电流
  float groupILoad_;          //负载电流
  float groupVValue_;          //组电压
  float groupVValueLast_;      //组电压上次值,借助来判断是否突降.
  ChargeStatus chargeStatus_;  // 0充电 1放电 2浮充
  ChargeStatus chargeStatusLast_;  // 记录状态变化前一次的状态

  GroupLimit groupLimit_;

  std::list<tuple<int, int, weak_ptr<Sensor>>> iSensors_;  //电流模块
  std::list<tuple<int, int, weak_ptr<Sensor>>> vSensors_;  //电压模块

  std::mutex mtxGroupConfig_;  //组配置信息锁，确保线程使用相关参数时，不被页面修改影响
  Xbat::Config::GroupInfo groupInfo_;            //组信息
  Xbat::Config::GroupParam groupParam_;          //组采集参数
  Xbat::Config::GroupThreshold groupThreshold_;  //组告警阀值参数

  std::vector<std::shared_ptr<Battery>> batterys_;  //电池模块

  std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;  //北向测点

  int alarmStatus_[6] = {0};  //告警状态：充电电流过高、放电电流过高、电压不均、内阻不均、组电压上限、组电压下限

  int valuePushMax_;

  shared_ptr<Config::ConfigSOC> soc_;
  int startBat;
  int collectRSuccessCount_;  //内阻测试成功个数
  IShm* mSnapshot_;
  char buffer_[SNAPSHORT_SIZE_GROUP];
  uint32_t loopcount = 0;
  bool batSohPrimedOnce_ = false;  // 是否已至少算过一次 SOH（放电结束或非放电时首次 GetBatAllVolumeAndTime）
  std::vector<float> batVFullAtDischargeStart_;  // 放电开始时各节电池电压(V)，用于 SOH 估算
  std::vector<float> batRemainVolumeAtDischargeStart_;  // 放电开始时各节电池剩余容量(%)
  int lastDepth_ = -1;  // 上次放电深度，每个 Group 独立
};
//初始化全部内阻、电流、电压模块，
}
