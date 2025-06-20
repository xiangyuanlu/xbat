#include <ConfigGroup.h>
#include <UtilTime.h>
#include <spdlog/spdlog.h>
#include <stdlib.h>

using namespace Xbat::Util;

namespace Xbat {
namespace Config {

bool GroupThreshold::CheckGroupThreshold() {
    //校验值是否符号范围要求
//    if (max_vol < 0.001 || max_vol > 1000) return false;//(0~1000]
//    if (min_vol < 0.001 || min_vol > 1000) return false;//(0~1000]
//    if (max_vol <= min_vol) return false;
//
//    if (max_fc_vol < 0.001 || max_fc_vol > 1000) return false;//(0~1000]
//    if (min_fc_vol < 0.001 || min_fc_vol > 1000) return false;//(0~1000]
//    if (max_fc_vol <= min_fc_vol) return false;
//
//    if (max_c_vol < 0.001 || max_c_vol > 1000) return false;//(0~1000]
//    if (min_dc_vol < 0.001 || min_dc_vol > 1000) return false;//(0~1000]
//    if (max_equ_vol < 0.001 || max_equ_vol > 1000) return false;//(0~1000]
//
//    if (max_temp < -100 || max_temp > 100) return false;//[-100~100]
//    if (min_temp < -100 || min_temp > 100) return false;//[-100~100]
//    if (max_temp <= min_temp) return false;
//
//    if (max_c_cur < 0 || max_c_cur > 1000) return false;//[0~1000]
//    if (max_dc_cur < 0 || max_dc_cur > 1000) return false;//[0~1000]
//
//    if (max_equ_ir < 0 || max_equ_ir > 1000) return false;//[0~1000]
//    if (max_rc_ir < 0 || max_rc_ir > 100) return false;//[0~100]
//    if (max_t_change < 0.01 || max_t_change > 10) return false;//(0~10]

    if (max_vol_isValid() && min_vol_isValid() && max_vol <= min_vol) return false;

    if (max_fc_vol_isValid() && min_fc_vol_isValid() && max_fc_vol <= min_fc_vol) return false;

    if (max_temp_isValid() && min_temp_isValid() && max_temp <= min_temp) return false;

    return true;
}


bool GroupThreshold::max_vol_isValid() {
    if (max_vol < 0.001 || max_vol > 1000) return false;//(0~1000]
    return true;
}
bool GroupThreshold::min_vol_isValid() {
    if (min_vol < 0.001 || min_vol > 1000) return false;//(0~1000]
    return true;
}
bool GroupThreshold::max_fc_vol_isValid() {
    if (max_fc_vol < 0.001 || max_fc_vol > 1000) return false;//(0~1000]
    return true;
}
bool GroupThreshold::min_fc_vol_isValid() {
    if (min_fc_vol < 0.001 || min_fc_vol > 1000) return false;//(0~1000]
    return true;
}
bool GroupThreshold::max_c_vol_isValid() {
    if (max_c_vol < 0.001 || max_c_vol > 1000) return false;//(0~1000]
    return true;
}
bool GroupThreshold::min_dc_vol_isValid() {
    if (min_dc_vol < 0.001 || min_dc_vol > 1000) return false;//(0~1000]
    return true;
}
bool GroupThreshold::max_equ_vol_isValid() {
    if (max_equ_vol < 0.001 || max_equ_vol > 1000) return false;//(0~1000]
    return true;
}
bool GroupThreshold::max_temp_isValid() {
    if (max_temp < -100 || max_temp > 100) return false;//[-100~100]
    if (fabs(max_temp - min_temp) < 0.01) return false;
    return true;
}
bool GroupThreshold::min_temp_isValid() {
    if (min_temp < -100 || min_temp > 100) return false;//[-100~100]
    if (fabs(max_temp - min_temp) < 0.01) return false;
    return true;
}
bool GroupThreshold::max_c_cur_isValid() {
    if (max_c_cur < 0.01 || max_c_cur > 1000) return false;//[0~1000]
    return true;
}
bool GroupThreshold::max_dc_cur_isValid() {
    if (max_dc_cur < 0.01 || max_dc_cur > 1000) return false;//[0~1000]
    return true;
}
bool GroupThreshold::max_rc_ir_isValid() {
    if (max_equ_ir < 0.01 || max_equ_ir > 1000) return false;//[0~1000]
    return true;
}
bool GroupThreshold::max_equ_ir_isValid() {
    if (max_rc_ir < 0.01 || max_rc_ir > 100) return false;//[0~100]
    return true;
}
bool GroupThreshold::max_t_change_isValid() {
    if (max_t_change < 0.001 || max_t_change > 10) return false;//(0~10]
    return true;
}

ConfigGroup::ConfigGroup() {
  PeelFile("group.toml");
  fullPath_ = CurrentDir() + "/Config/group.toml";
  tableToml_ = toml::parse_file(fullPath_);
}

ConfigGroup::~ConfigGroup() {}

ConfigGroup& ConfigGroup::GetInstance() {
  static ConfigGroup cfgGroup;
  return cfgGroup;
}

toml::table* ConfigGroup::GetGroupTable(int groupId) {
  toml::array* groupArr = tableToml_["bat_group"].as_array();
  if (!groupArr) {
    return nullptr;
  }

  for (toml::node& elem : *groupArr) {
    auto group = elem.as_table();
    if ((*group)["id"].value_or(-1) == groupId) {
      return group;
    }
  }
  return nullptr;
}

GroupInfo ConfigGroup::GetGroupInfo(int groupId) {
  GroupInfo groupInfo;
  auto group = GetGroupTable(groupId);
  if (!group) {
    return groupInfo;
  }
  groupInfo.brand = (*group)["info"]["brand"].value_or("");
  groupInfo.model = (*group)["info"]["model"].value_or("");
  groupInfo.std_vol = (*group)["info"]["std_vol"].value_or(0.0f);
  groupInfo.std_fc_vol = (*group)["info"]["std_fc_vol"].value_or(0.0f);
  groupInfo.std_cap = (*group)["info"]["std_cap"].value_or(0.0f);
  groupInfo.cur_range = (*group)["info"]["cur_range"].value_or(0.0f);
  groupInfo.vol_range = (*group)["info"]["vol_range"].value_or(0.0f);
  groupInfo.ir_bm = (*group)["info"]["ir_bm"].value_or(0.0f);
  groupInfo.load_cur = (*group)["info"]["load_cur"].value_or(0.0f);
  groupInfo.soc_file = (*group)["info"]["soc_file"].value_or("");

  return groupInfo;
}

GroupParam ConfigGroup::GetGroupParam(int groupId) {
  GroupParam groupParam;
  auto group = GetGroupTable(groupId);
  if (!group) {
    return groupParam;
  }
  groupParam.r_cycle = (*group)["param"]["r_cycle"].value_or(30);
  groupParam.r_time = (*group)["param"]["r_time"].value_or(82800);
  groupParam.r_last_time = (*group)["param"]["r_last_time"].value_or(0);
  groupParam.r_next_time = (*group)["param"]["r_next_time"].value_or(0);
  groupParam.c_cur = (*group)["param"]["c_cur"].value_or(5);
  groupParam.dc_cur = (*group)["param"]["dc_cur"].value_or(-5);
  groupParam.c_cycle = (*group)["param"]["c_cycle"].value_or(60);
  groupParam.fc_cycle = (*group)["param"]["fc_cycle"].value_or(60);
  groupParam.dc_cycle = (*group)["param"]["dc_cycle"].value_or(3);
  groupParam.try_cnt = (*group)["param"]["try_cnt"].value_or(2);
  return groupParam;
}

GroupThreshold ConfigGroup::GetGroupThreshold(int groupId) {
  GroupThreshold groupThreshold;
  auto group = GetGroupTable(groupId);
  if (!group) {
    return groupThreshold;
  }
  groupThreshold.max_vol = (*group)["threshold"]["max_vol"].value_or(-99999.0f);
  groupThreshold.min_vol = (*group)["threshold"]["min_vol"].value_or(-99999.0f);
  groupThreshold.max_fc_vol = (*group)["threshold"]["max_fc_vol"].value_or(-99999.0f);
  groupThreshold.min_fc_vol = (*group)["threshold"]["min_fc_vol"].value_or(-99999.0f);
  groupThreshold.max_c_vol = (*group)["threshold"]["max_c_vol"].value_or(-99999.0f);
  groupThreshold.min_dc_vol = (*group)["threshold"]["min_dc_vol"].value_or(-99999.0f);
  groupThreshold.max_equ_vol = (*group)["threshold"]["max_equ_vol"].value_or(-99999.0f);
  groupThreshold.max_temp = (*group)["threshold"]["max_temp"].value_or(-99999.0f);
  groupThreshold.min_temp = (*group)["threshold"]["min_temp"].value_or(-99999.0f);
  groupThreshold.max_c_cur = (*group)["threshold"]["max_c_cur"].value_or(-99999.0f);
  groupThreshold.max_dc_cur = (*group)["threshold"]["max_dc_cur"].value_or(-99999.0f);
  groupThreshold.max_rc_ir = (*group)["threshold"]["max_rc_ir"].value_or(-99999.0f);
  groupThreshold.max_equ_ir = (*group)["threshold"]["max_equ_ir"].value_or(-99999.0f);
  groupThreshold.max_t_change = (*group)["threshold"]["max_t_change"].value_or(-99999.0f);
  return groupThreshold;
}

int ConfigGroup::SetGroupInfo(int groupId, const GroupInfo& data) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }

  toml::table info;
  info.insert_or_assign("brand", data.brand);
  info.insert_or_assign("model", data.model);
  info.insert_or_assign("std_vol", data.std_vol);
  info.insert_or_assign("std_fc_vol", data.std_fc_vol);
  info.insert_or_assign("std_cap", data.std_cap);
  info.insert_or_assign("cur_range", data.cur_range);
  info.insert_or_assign("vol_range", data.vol_range);
  info.insert_or_assign("ir_bm", data.ir_bm);
  info.insert_or_assign("load_cur", data.load_cur);
  info.insert_or_assign("soc_file", data.soc_file);
  info.is_inline(true);

  group->insert_or_assign("info", info);
  return 0;
}

int ConfigGroup::SetGroupParam(int groupId, const GroupParam& data) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::table param;
  param.insert_or_assign("r_cycle", data.r_cycle);
  param.insert_or_assign("r_time", data.r_time);
  if (data.r_last_time > 0) {
    param.insert_or_assign("r_last_time", data.r_last_time);
  } else {
    param.insert_or_assign("r_last_time", 0);
  }
  param.insert_or_assign("r_next_time", data.r_next_time);
  param.insert_or_assign("c_cur", data.c_cur);
  param.insert_or_assign("dc_cur", data.dc_cur);
  param.insert_or_assign("c_cycle", data.c_cycle);
  param.insert_or_assign("fc_cycle", data.fc_cycle);
  param.insert_or_assign("dc_cycle", data.dc_cycle);
  param.insert_or_assign("try_cnt", data.try_cnt);
  param.is_inline(true);
  group->insert_or_assign("param", param);
  return 0;
}

int ConfigGroup::SetGroupThreshold(int groupId, const GroupThreshold& data) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::table threshold;
  threshold.insert_or_assign("max_vol", data.max_vol);
  threshold.insert_or_assign("min_vol", data.min_vol);
  threshold.insert_or_assign("max_fc_vol", data.max_fc_vol);
  threshold.insert_or_assign("min_fc_vol", data.min_fc_vol);
  threshold.insert_or_assign("max_c_vol", data.max_c_vol);
  threshold.insert_or_assign("min_dc_vol", data.min_dc_vol);
  threshold.insert_or_assign("max_equ_vol", data.max_equ_vol);
  threshold.insert_or_assign("max_temp", data.max_temp);
  threshold.insert_or_assign("min_temp", data.min_temp);
  threshold.insert_or_assign("max_c_cur", data.max_c_cur);
  threshold.insert_or_assign("max_dc_cur", data.max_dc_cur);
  threshold.insert_or_assign("max_rc_ir", data.max_rc_ir);
  threshold.insert_or_assign("max_equ_ir", data.max_equ_ir);
  threshold.insert_or_assign("max_t_change", data.max_t_change);
  threshold.is_inline(true);
  group->insert_or_assign("threshold", threshold);

  return 0;
}
int ConfigGroup::DelGroupThreshold(int groupId) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  group->erase("threshold");

  return 0;
}


int ConfigGroup::AddGroup(int groupId) {
  //如果已经存在组，直接返回
  toml::array* groupArr = tableToml_["bat_group"].as_array();
  if (!groupArr) {
    toml::array arr;
    tableToml_.insert_or_assign("bat_group", std::move(arr));
    groupArr = tableToml_["bat_group"].as_array();
    if (!groupArr) {
      return -1;
    }
  }

  auto groupPtr = GetGroupTable(groupId);
  if (groupPtr) {
    return 0;
  }

  //不存在：添加并设置全部默认参数
  toml::table group;
  group.insert_or_assign("id", groupId);

  toml::array battery;
  group.insert_or_assign("battery", std::move(battery));

  toml::array groupISensor;
  group.insert_or_assign("groupISensor", std::move(groupISensor));

  toml::array groupVSensor;
  group.insert_or_assign("groupVSensor", std::move(groupVSensor));

  auto pos = groupArr->begin();
  for (; pos != groupArr->end(); pos++) {
    if ((*(pos->as_table()))["id"].value_or(0) > groupId) {
      break;
    }
  }
  groupArr->insert(pos, group);

  GroupInfo info;
  SetGroupInfo(groupId, info);

  GroupParam param;
  param.r_next_time = UtilTime::GetTodayMorningCount() + param.r_cycle * 24 * 60 * 60 + param.r_time;
  SetGroupParam(groupId, param);

  GroupThreshold threshold;
  SetGroupThreshold(groupId, threshold);
  return 0;
}

int ConfigGroup::DelGroup(int groupId) {
  std::unique_lock<mutex> lk(mtxFile_);
  toml::array* groupArr = tableToml_["bat_group"].as_array();
  if (!groupArr) {
    return -1;
  }

  auto pos = groupArr->begin();
  for (; pos != groupArr->end(); pos++) {
    if ((*(pos->as_table()))["id"].value_or(0) == groupId) {
      groupArr->erase(pos);
      break;
    }
  }
  return 0;
}

int ConfigGroup::AddGroupBattery(int groupId, int port, int addr) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::array* batArr = (*group)["battery"].as_array();
  if (!batArr) {
    return -2;
  }

  toml::table bat;
  bat.insert_or_assign("port", port);
  bat.insert_or_assign("addr", addr);
  bat.insert_or_assign("r_value", -99999.0f);
  bat.insert_or_assign("r_init", 0.0f);
  bat.is_inline(true);

  auto pos = batArr->begin();
  for (; pos != batArr->end(); pos++) {
    int tp = (*(pos->as_table()))["port"].value_or(0);
    int ta = (*(pos->as_table()))["addr"].value_or(0);
    if (tp == port) {
      if (ta == addr) {
        return 0;
      }
      if (ta > addr) {
        batArr->insert(pos, bat);
        return 0;
      }
    }

    if (tp > port) {
      batArr->insert(pos, bat);
      return 0;
    }
  }
  batArr->insert(pos, bat);
  return 0;
}

int ConfigGroup::DelGroupBattery(int groupId, int port, int addr) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::array* batArr = (*group)["battery"].as_array();
  if (!batArr) {
    return -2;
  }

  auto pos = batArr->begin();
  for (; pos != batArr->end(); pos++) {
    int tp = (*(pos->as_table()))["port"].value_or(0);
    int ta = (*(pos->as_table()))["addr"].value_or(0);
    if (tp == port && ta == addr) {
      batArr->erase(pos);
      break;
    }
  }
  return 0;
}

int ConfigGroup::AddGroupISensor(int groupId, int port, int addr) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::array* sensorArr = (*group)["groupISensor"].as_array();
  if (!sensorArr) {
    return -2;
  }

  toml::table sensor;
  sensor.insert_or_assign("port", port);
  sensor.insert_or_assign("addr", addr);
  sensor.is_inline(true);

  auto pos = sensorArr->begin();
  for (; pos != sensorArr->end(); pos++) {
    int tp = (*(pos->as_table()))["port"].value_or(0);
    int ta = (*(pos->as_table()))["addr"].value_or(0);
    if (tp == port) {
      if (ta == addr) {
        return 0;
      }
      if (ta > addr) {
        sensorArr->insert(pos, sensor);
        return 0;
      }
    }

    if (tp > port) {
      sensorArr->insert(pos, sensor);
      return 0;
    }
  }
  sensorArr->insert(pos, sensor);
  return 0;
}

int ConfigGroup::DelGroupISensor(int groupId, int port, int addr) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::array* sensorArr = (*group)["groupISensor"].as_array();
  if (!sensorArr) {
    return -2;
  }

  auto pos = sensorArr->begin();
  for (; pos != sensorArr->end(); pos++) {
    int tp = (*(pos->as_table()))["port"].value_or(0);
    int ta = (*(pos->as_table()))["addr"].value_or(0);
    if (tp == port && ta == addr) {
      sensorArr->erase(pos);
      break;
    }
  }
  return 0;
}

int ConfigGroup::AddGroupVSensor(int groupId, int port, int addr) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::array* sensorArr = (*group)["groupVSensor"].as_array();
  if (!sensorArr) {
    return -2;
  }

  toml::table sensor;
  sensor.insert_or_assign("port", port);
  sensor.insert_or_assign("addr", addr);
  sensor.is_inline(true);

  auto pos = sensorArr->begin();
  for (; pos != sensorArr->end(); pos++) {
    int tp = (*(pos->as_table()))["port"].value_or(0);
    int ta = (*(pos->as_table()))["addr"].value_or(0);
    if (tp == port) {
      if (ta == addr) {
        return 0;
      }
      if (ta > addr) {
        sensorArr->insert(pos, sensor);
        return 0;
      }
    }

    if (tp > port) {
      sensorArr->insert(pos, sensor);
      return 0;
    }
  }
  sensorArr->insert(pos, sensor);
  return 0;
}

int ConfigGroup::DelGroupVSensor(int groupId, int port, int addr) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::array* sensorArr = (*group)["groupVSensor"].as_array();
  if (!sensorArr) {
    return -2;
  }

  auto pos = sensorArr->begin();
  for (; pos != sensorArr->end(); pos++) {
    int tp = (*(pos->as_table()))["port"].value_or(0);
    int ta = (*(pos->as_table()))["addr"].value_or(0);
    if (tp == port && ta == addr) {
      sensorArr->erase(pos);
      break;
    }
  }
  return 0;
}

int ConfigGroup::GetGroupId(int groupId) {
  auto group = GetGroupTable(groupId);
  if (group) return (*group)["id"].value_or(-1);
  return -1;
}

int ConfigGroup::GetGroupBatNum(int groupId) {
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }

  auto arr = (*group)["battery"].as_array();
  if (arr != nullptr) {
    return arr->size();
  }
  return 0;
}

tuple<int, int, float, float, int, float> ConfigGroup::GetGroupBattery(int groupId, int index) {
  auto group = GetGroupTable(groupId);
  if (!group) {
    return {-1, -1, 0, -1, 0, 0};
  }

  int port = (*group)["battery"][index]["port"].value_or(-1);
  int addr = (*group)["battery"][index]["addr"].value_or(-1);
  float r_value = (*group)["battery"][index]["r_value"].value_or(0.0f);
  float allVolume = (*group)["battery"][index]["discharge_volume"].value_or(-1.0f);
  int allTime = (*group)["battery"][index]["discharge_time"].value_or(0);
  float r_init = (*group)["battery"][index]["r_init"].value_or(0.0f);
  return {port, addr, r_value, allVolume, allTime, r_init};
}

int ConfigGroup::GetGroupISensorNum(int groupId) {
  auto group = GetGroupTable(groupId);
  if (!group) {
    return 0;
  }

  auto arr = (*group)["groupISensor"].as_array();
  if (arr != nullptr) {
    return (*group)["groupISensor"].as_array()->size();
  }
  return 0;
}

tuple<int, int> ConfigGroup::GetGroupISensor(int groupId, int index) {
  auto group = GetGroupTable(groupId);
  if (!group) {
    return {-1, -1};
  }
  int port = (*group)["groupISensor"][index]["port"].value_or(-1);
  int addr = (*group)["groupISensor"][index]["addr"].value_or(-1);
  return {port, addr};
}

int ConfigGroup::GetGroupVSensorNum(int groupId) {
  auto group = GetGroupTable(groupId);
  if (!group) {
    return 0;
  }
  auto arr = (*group)["groupVSensor"].as_array();
  if (arr != nullptr) {
    return (*group)["groupVSensor"].as_array()->size();
  }
  return 0;
}

tuple<int, int> ConfigGroup::GetGroupVSensor(int groupId, int index) {
  auto group = GetGroupTable(groupId);
  if (!group) {
    return {-1, -1};
  }
  int port = (*group)["groupVSensor"][index]["port"].value_or(-1);
  int addr = (*group)["groupVSensor"][index]["addr"].value_or(-1);
  return {port, addr};
}

int ConfigGroup::SetRSensorRValue(int groupId, int index, float value, bool r_init) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  auto bat = (*group)["battery"][index].as_table();
  if (bat) {
    if(false == r_init){
      bat->insert_or_assign("r_value", value);
    }else{
      bat->insert_or_assign("r_init", value);
    }
  }
  return 0;
}


int ConfigGroup::SetAiCaliParam(int groupId, float k, float b){

  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::table info;
  info.insert_or_assign("k", k);
  info.insert_or_assign("b", b);
  info.is_inline(true);

  group->insert_or_assign("aiclai", info);
  return 0;
}

tuple<float, float> ConfigGroup::GetAiCaliParam(int groupId){
  auto group = GetGroupTable(groupId);
  if (!group) {
    return {1.0f, 0.0f};
  }
  float k = (*group)["aiclai"]["k"].value_or(1.0f);
  float b = (*group)["aiclai"]["b"].value_or(0.0f);
  return {k, b};
}

int ConfigGroup::SetCapCheckParam(int groupId, float i_dis, float vol_dis, float v_g_thr, float v_b_thr, float t_b_thr, float tm){

  std::unique_lock<mutex> lk(mtxFile_);
  tableToml_.insert_or_assign("cap_check_groupid", groupId);

  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::table info;
  info.insert_or_assign("i_discharge", i_dis);
  info.insert_or_assign("vol_discharge", vol_dis);
  info.insert_or_assign("v_group_thr", v_g_thr);
  info.insert_or_assign("v_bat_thr", v_b_thr);
  info.insert_or_assign("t_bat_thr", t_b_thr);
  info.insert_or_assign("time_discharge", tm);
  info.is_inline(true);

  group->insert_or_assign("capcheck", info);

  return 0;
}
tuple<float, float, float, float, float, float> ConfigGroup::GetCapCheckParam(int groupId){
  auto group = GetGroupTable(groupId);
  if (!group) {
    return {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f};
  }
  float i_d = (*group)["capcheck"]["i_discharge"].value_or(0.0f);
  float v_d = (*group)["capcheck"]["vol_discharge"].value_or(0.0f);
  float v_g = (*group)["capcheck"]["v_group_thr"].value_or(0.0f);
  float v_b = (*group)["capcheck"]["v_bat_thr"].value_or(0.0f);
  float t_b = (*group)["capcheck"]["t_bat_thr"].value_or(0.0f);
  float tm = (*group)["capcheck"]["time_discharge"].value_or(0.0f);

  return {i_d, v_d, v_g, v_b, t_b, tm};
}

int ConfigGroup::GetCapCheckGroupId(){
    return tableToml_["cap_check_groupid"].value_or(0);
}

int ConfigGroup::SetCapSoh(int groupId, int soh){
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  toml::table info;
  info.insert_or_assign("soh", soh);
  info.is_inline(true);

  group->insert_or_assign("capinfo", info);
  return 0;
}

int ConfigGroup::GetCapSoh(int groupId){
  auto group = GetGroupTable(groupId);
  if (!group) {
    return 0;
  }
  int soh = (*group)["capinfo"]["soh"].value_or(0);
  return soh;
}

int ConfigGroup::SetRSensorDischargeInfo(int groupId, int index, float fVolume, int dTime) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  auto bat = (*group)["battery"][index].as_table();
  if (bat) {
    bat->insert_or_assign("discharge_volume", fVolume);
    bat->insert_or_assign("discharge_time", dTime);
  }
  return 0;
}

}  // namespace Config
}  // namespace Xbat