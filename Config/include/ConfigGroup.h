#pragma once
#include <Config.h>

#include <map>
#include <vector>

#include "../../Bat/include/Monitor/MetricManager.h"
#include "../../Bat/include/Monitor/Telemetry.h"
#include "../../Bat/include/XbatDefine.h"
// #include <Monitor/MetricManager.h>

namespace Xbat {
namespace Config {

class GroupInfo {
 public:
  string brand = "";       //电池品牌
  string model = "";       //型号
  float std_vol = 0.0;     //标称电压
  float std_fc_vol = 0.0;  //浮充电压
  float std_cap = 0.0;     //标称容量
  float cur_range = 0.0;   //电流量程
  float vol_range = 0.0;   //电压量程
  float ir_bm = 0.0;       //内阻基准
  float load_cur = 0.0;    //预估负载电流
  string soc_file = "";    //参数文档名称
};

class GroupParam {
 public:
  int r_cycle = 30;     //内阻采集周期，天
  int r_time = 82800;   //"内阻采集当天时刻(23:00:00)
  int r_last_time = 0;  //内阻上次采集的时间(2020-01-01 23:00:00)
  int r_next_time = 0;  //内阻下次采集的时间(2020-01-01 23:00:00)
  float c_cur = 5;      //充电判断条件(A)
  float dc_cur = -5;    //放电判断条件(A)
  int c_cycle = 3;      //充电下采集周期(s)
  int fc_cycle = 60;    //浮充下采集周期(s)
  int dc_cycle = 3;     //放电下采集周期(s)
  int try_cnt = 2;      //采集重试次数
};

class GroupThreshold {
 public:
  float max_vol = -1;        //组电压上限
  float min_vol = 0.0;       //组电压下限
  float max_fc_vol = 0.0;    //浮充电压上限
  float min_fc_vol = 0.0;    //浮充电压下限
  float max_c_vol = 0.0;     //充电电压上限
  float min_dc_vol = 0.0;    //放电电压下限
  float max_equ_vol = 0.0;   //电压均衡度门限
  float max_temp = 0.0;      //温度上限
  float min_temp = 0.0;      //温度下限
  float max_c_cur = 0.0;     //充电电流上限
  float max_dc_cur = 0.0;    //放电电流上限
  float max_rc_ir = 0.0;     //电阻变化率上限
  float max_equ_ir = 0.0;    //内阻均衡度上限
  float max_t_change = 0.0;  //温度变化率上限
};

class ConfigGroup : public Config {
 public:
  static ConfigGroup& GetInstance();

  int GetGroupId(int index);  // check group is exist

  GroupInfo GetGroupInfo(int groupId);
  GroupParam GetGroupParam(int groupId);
  GroupThreshold GetGroupThreshold(int groupId);

  int SetGroupInfo(int groupId, const GroupInfo& data);
  int SetGroupParam(int groupId, const GroupParam& data);
  int SetGroupThreshold(int groupId, const GroupThreshold& data);

  int AddGroup(int groupId);
  int DelGroup(int groupId);

  int AddGroupBattery(int groupId, int port, int addr);
  int DelGroupBattery(int groupId, int port, int addr);

  int AddGroupISensor(int groupId, int port, int addr);
  int DelGroupISensor(int groupId, int port, int addr);

  int AddGroupVSensor(int groupId, int port, int addr);
  int DelGroupVSensor(int groupId, int port, int addr);

  int GetGroupBatNum(int groupId);
  tuple<int, int, float, float, int> GetGroupBattery(int groupId, int index);

  int GetGroupISensorNum(int groupId);
  tuple<int, int> GetGroupISensor(int groupId, int index);

  int GetGroupVSensorNum(int groupId);
  tuple<int, int> GetGroupVSensor(int groupId, int index);

  int SetRSensorRValue(int group, int index, float value);

  int SetRSensorDischargeInfo(int groupId, int index, float fVolume, int dTime);

 private:
  ConfigGroup();

  ~ConfigGroup();

  ConfigGroup(const ConfigGroup&) = delete;

  ConfigGroup& operator=(const ConfigGroup&) = delete;

  toml::table* GetGroupTable(int groupId);

  // std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;  //北向测点
  std::shared_ptr<std::map<std::string, shared_ptr<Telemetry>>> cfgTelemetrys_[XBAT_MAX_GROUP_NUM];
  void InitTelemetry();
  void AddTelemetry(int groupId, string pid, string id, string name, string vtype, string unit,
                    function<shared_ptr<Metric>()> getter, function<int(string)> setter);
};
}  // namespace Config
}  // namespace Xbat
