#pragma once
#include <Config.h>

#include <map>
#include <vector>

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
  float max_vol = -99999;        //组电压上限
  float min_vol = -99999;       //组电压下限
  float max_fc_vol = -99999;    //浮充电压上限
  float min_fc_vol = -99999;    //浮充电压下限
  float max_c_vol = -99999;     //充电电压上限
  float min_dc_vol = -99999;    //放电电压下限
  float max_equ_vol = -99999;   //电压均衡度门限
  float max_temp = -99999;      //温度上限
  float min_temp = -99999;      //温度下限
  float max_c_cur = -99999;     //充电电流上限
  float max_dc_cur = -99999;    //放电电流上限
  float max_rc_ir = -99999;     //电阻变化率上限
  float max_equ_ir = -99999;    //内阻均衡度上限
  float max_t_change = -99999;  //温度变化率上限

  bool CheckGroupThreshold();
  bool max_vol_isValid();
  bool min_vol_isValid();
  bool max_fc_vol_isValid();
  bool min_fc_vol_isValid();
  bool max_c_vol_isValid();
  bool min_dc_vol_isValid();
  bool max_equ_vol_isValid();
  bool max_temp_isValid();
  bool min_temp_isValid();
  bool max_c_cur_isValid();
  bool max_dc_cur_isValid();
  bool max_rc_ir_isValid();
  bool max_equ_ir_isValid();
  bool max_t_change_isValid();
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
  int DelGroupThreshold(int groupId);

  int AddGroup(int groupId);
  int DelGroup(int groupId);

  int AddGroupBattery(int groupId, int port, int addr);
  int DelGroupBattery(int groupId, int port, int addr);

  int AddGroupISensor(int groupId, int port, int addr);
  int DelGroupISensor(int groupId, int port, int addr);

  int AddGroupVSensor(int groupId, int port, int addr);
  int DelGroupVSensor(int groupId, int port, int addr);

  int GetGroupBatNum(int groupId);
  tuple<int, int, float, float, int, float> GetGroupBattery(int groupId, int index);

  int GetGroupISensorNum(int groupId);
  tuple<int, int> GetGroupISensor(int groupId, int index);

  int GetGroupVSensorNum(int groupId);
  tuple<int, int> GetGroupVSensor(int groupId, int index);

  int SetRSensorRValue(int group, int index, float value, bool r_init=false);

  int SetRSensorDischargeInfo(int groupId, int index, float fVolume, int dTime);

  int SetAiCaliParam(int groupId, float k, float b);
  tuple<float, float> GetAiCaliParam(int groupId);

  int SetCapCheckParam(int groupId, float i_dis, float vol_dis, float v_g_thr, float v_b_thr, float t_b_thr, float tm);
  tuple<float, float, float, float, float, float> GetCapCheckParam(int groupId);
  int GetCapCheckGroupId();

  int SetCapSoh(int groupId, int soh);
  int GetCapSoh(int groupId);

 private:
  ConfigGroup();

  ~ConfigGroup();

  ConfigGroup(const ConfigGroup&) = delete;

  ConfigGroup& operator=(const ConfigGroup&) = delete;

  toml::table* GetGroupTable(int groupId);
};
}  // namespace Config
}  // namespace Xbat
