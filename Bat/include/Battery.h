#pragma once
#include <AlarmManager.h>
#include <Transfer/Sensor.h>

#include <cinatra/nlohmann_json.hpp>

#include "Monitor/Telemetry.h"
using json = nlohmann::json;

namespace Xbat {
const int32_t STORE_FAC = 1000;
//store to value* 1000
typedef struct BATTERY_INFO_UNIT {
  int32_t batIndex;
  int32_t vValue;  //电压
  int32_t rValue;  //内阻
  int32_t tValue;  //温度
  int32_t tRate;   //温度变化率
  //计算值
  int32_t vEquilibrium;  //电压均衡度
  int32_t rEquilibrium;  //内阻均衡度
  int32_t rRate;         //内阻变化率

  int32_t remainVolume;        //剩余放电容量
  int32_t remainTime;            //剩余放电时间
  int32_t soh;                   //健康度
}BatInfoUnit;

class Battery : public Transfer::Transaction {
  friend class Group;

 public:
  Battery(int port, int group, int addr, int batIndex, float fR, float fR_base, int pushTime, float allVolume,
          int allTime, float fR_init);
  ~Battery();

  json GetInfo(bool r_only= false);
  void Start();
  void Stop();

  int Invalidate(int mod) override;

  tuple<float, float, float, int, int, bool, float> GetMeasureData();
  tuple<float, float, float, int, int, bool, float> GetLegalMeasureData();
  tuple<float, int, int> GetRemainData();
  tuple<float, float, float, float> GetCalcData();    //获取计算结果,电压均衡\ 内阻基准\ 内阻变化率 内阻均衡

  int GetPort();
  int GetAddr();

  shared_ptr<Sensor> GetSensor();
  //设置电池的告警值
  void SetAlarm(AlarmType type, bool alarm);

  void SetRInit(float r, bool key = false);
  tuple<float, float, float> GetRInfo();

  void InitValue(BatInfoUnit &binfo);
 private:
  void InitTelemetry();
  void AddTelemetry(string pid, string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter);

 protected:
  int batIndex_;  //蓄电池组内索引
  int port_;      // xbus端口号
  int group_;     //组号
  int addr_;      //模块地址

  //采集值
  float vValue_;  //电压
  float rValue_;  //内阻
  float tValue_;  //温度
  float tRate_;   //温度变化率

  //计算值
  float fRBase_;        //内阻基准值
  float fRInit_;        //内组初始值
  float vEquilibrium_;  //电压均衡度
  float rEquilibrium_;  //内阻均衡度
  float rRate_;         //内阻变化率

  int lastMeasureTime_;  //上次数据采集时间（电压、温度）

  float remainVolume_;        //剩余放电容量
  int remainTime_;            //剩余放电时间
  int soh_;                   //健康度
  float allDischargeVolume_;  //可放电容量(Ah)
  int allDischargeTime_;      //可放电时间

  //扩充告警信息
  bool v_fc_too_large_ = false;           //浮充电压过大
  bool v_fc_too_small_ = false;           //浮充电压小
  bool v_charge_too_large_ = false;       //充电电压过大
  bool v_discharge_too_small_ = false;    //放电电压过小
  bool v_equilibrium_too_large_ = false;  //电池均电压衡度过大
  bool t_too_large_ = false;              //温度过高
  bool t_too_small_ = false;              //温度过低
  bool r_equilibrium_too_large_ = false;  //电池均内阻衡度过大
  bool r_change_too_large_ = false;       // 内阻变化率过大
  bool t_change_too_large_ = false;       // 温度变化率过大
 private:
  weak_ptr<Sensor> sensor_;  //模块对象

  int lastMeasureRTime_;  //上次内阻采集时间
  bool rValueUpdate_;     //内阻值更新标识（内阻值是否更新）

  std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;  //北向测点

  int valuePushMax_;  //周期推送时间
};
}  // namespace Xbat
