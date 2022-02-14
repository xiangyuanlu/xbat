#include <ConfigGroup.h>
#include <UtilTime.h>
#include <spdlog/spdlog.h>
#include <stdlib.h>

using namespace Xbat::Util;

namespace Xbat {
namespace Config {

ConfigGroup::ConfigGroup() {
  PeelFile("group.toml");
  fullPath_ = CurrentDir() + "/Config/group.toml";
  tableToml_ = toml::parse_file(fullPath_);
  //初始化测点模板
  for (int i = 0; i < XBAT_MAX_GROUP_NUM; i++) {
    cfgTelemetrys_[i] = std::make_shared<std::map<std::string, shared_ptr<Telemetry>>>();
  }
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
  groupThreshold.max_vol = (*group)["threshold"]["max_vol"].value_or(0.0f);
  groupThreshold.min_vol = (*group)["threshold"]["min_vol"].value_or(0.0f);
  groupThreshold.max_fc_vol = (*group)["threshold"]["max_fc_vol"].value_or(0.0f);
  groupThreshold.min_fc_vol = (*group)["threshold"]["min_fc_vol"].value_or(0.0f);
  groupThreshold.max_c_vol = (*group)["threshold"]["max_c_vol"].value_or(0.0f);
  groupThreshold.min_dc_vol = (*group)["threshold"]["min_dc_vol"].value_or(0.0f);
  groupThreshold.max_equ_vol = (*group)["threshold"]["max_equ_vol"].value_or(0.0f);
  groupThreshold.max_temp = (*group)["threshold"]["max_temp"].value_or(0.0f);
  groupThreshold.min_temp = (*group)["threshold"]["min_temp"].value_or(0.0f);
  groupThreshold.max_c_cur = (*group)["threshold"]["max_c_cur"].value_or(0.0f);
  groupThreshold.max_dc_cur = (*group)["threshold"]["max_dc_cur"].value_or(0.0f);
  groupThreshold.max_rc_ir = (*group)["threshold"]["max_rc_ir"].value_or(0.0f);
  groupThreshold.max_equ_ir = (*group)["threshold"]["max_equ_ir"].value_or(0.0f);
  groupThreshold.max_t_change = (*group)["threshold"]["max_t_change"].value_or(0.0f);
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

int ConfigGroup::AddGroup(int groupId) {
  //如果已经存在组，直接返回
  toml::array* groupArr = tableToml_["bat_group"].as_array();
  if (!groupArr) {
    toml::array arr;
    tableToml_.insert_or_assign("bat_group", std::forward<toml::array>(arr));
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
  group.insert_or_assign("battery", std::forward<toml::array>(battery));

  toml::array groupISensor;
  group.insert_or_assign("groupISensor", std::forward<toml::array>(groupISensor));

  toml::array groupVSensor;
  group.insert_or_assign("groupVSensor", std::forward<toml::array>(groupVSensor));

  auto pos = groupArr->begin();
  for (pos; pos != groupArr->end(); pos++) {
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
  for (pos; pos != groupArr->end(); pos++) {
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
  bat.insert_or_assign("r_value", 0.0f);
  bat.is_inline(true);

  auto pos = batArr->begin();
  for (pos; pos != batArr->end(); pos++) {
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
  for (pos; pos != batArr->end(); pos++) {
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
  for (pos; pos != sensorArr->end(); pos++) {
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
  for (pos; pos != sensorArr->end(); pos++) {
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
  for (pos; pos != sensorArr->end(); pos++) {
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
  for (pos; pos != sensorArr->end(); pos++) {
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

tuple<int, int, float, float, int> ConfigGroup::GetGroupBattery(int groupId, int index) {
  auto group = GetGroupTable(groupId);
  if (!group) {
    return {-1, -1, 0, -1, 0};
  }

  int port = (*group)["battery"][index]["port"].value_or(-1);
  int addr = (*group)["battery"][index]["addr"].value_or(-1);
  float r_value = (*group)["battery"][index]["r_value"].value_or(0.0f);
  float allVolume = (*group)["battery"][index]["discharge_volume"].value_or(-1.0f);
  int allTime = (*group)["battery"][index]["discharge_time"].value_or(0);
  return {port, addr, r_value, allVolume, allTime};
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

int ConfigGroup::SetRSensorRValue(int groupId, int index, float value) {
  std::unique_lock<mutex> lk(mtxFile_);
  auto group = GetGroupTable(groupId);
  if (!group) {
    return -1;
  }
  auto bat = (*group)["battery"][index].as_table();
  if (bat) {
    bat->insert_or_assign("r_value", value);
  }
  return 0;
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

void ConfigGroup::InitTelemetry() {
  //    pid + id
  // 0_groupId + type_group(or bat, 0 is group)_index
  string pid = "group_config";

  //对所有组的告警阈值测点进行初始化
  for (int g_index = 0; g_index < XBAT_MAX_GROUP_NUM; g_index++) {
    auto telem =
        std::make_shared<Telemetry>(pid, "0_" + to_string(g_index + 1), "Group-Threshold" + to_string(g_index + 1));
    auto g_telemetry = cfgTelemetrys_[g_index];
    g_telemetry->insert({"0_" + to_string(g_index + 1), telem});
    MetricManager::GetInstance().AddTelemetry(telem);  //跟
    //配置从2开始，避免与Group中的ID重复,manager中存储的是 pid+id
    pid = "0_" + to_string(g_index + 1);

    AddTelemetry(
        g_index, pid, "2_0_1", "组电压上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_vol, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_vol = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max vol error rc:{0}", rc);
          }
          return rc;
        });

    AddTelemetry(
        g_index, pid, "2_0_2", "组电压下限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).min_vol, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.min_vol = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold min vol error rc:{0}", rc);
          }
          return rc;
        });

    //浮充电压上限
    AddTelemetry(
        g_index, pid, "2_0_3", "浮充电压上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_fc_vol, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_fc_vol = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max fc vol error rc:{0}", rc);
          }
          return rc;
        });

    AddTelemetry(
        g_index, pid, "2_0_4", "浮充电压下限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).min_fc_vol, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.min_fc_vol = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold min fc vol rc:{0}", rc);
          }
          return rc;
        });

    AddTelemetry(
        g_index, pid, "2_0_5", "充电电压上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_c_vol, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_c_vol = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_c_vol rc:{0}", rc);
          }
          return rc;
        });

    AddTelemetry(
        g_index, pid, "2_0_6", "放电电压下限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).min_dc_vol, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.min_dc_vol = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold min_dc_vol rc:{0}", rc);
          }
          return rc;
        });

    AddTelemetry(
        g_index, pid, "2_0_7", "电压均衡度门限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_equ_vol, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_equ_vol = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_equ_vol rc:{0}", rc);
          }
          return rc;
        });

    AddTelemetry(
        g_index, pid, "2_0_8", "温度上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_temp, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_temp = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_temp rc:{0}", rc);
          }
          return rc;
        });
    AddTelemetry(
        g_index, pid, "2_0_9", "温度下限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).min_temp, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.min_temp = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold min_temp rc:{0}", rc);
          }
          return rc;
        });
    AddTelemetry(
        g_index, pid, "2_0_10", "充电电流上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_c_cur, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_c_cur = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_c_cur rc:{0}", rc);
          }
          return rc;
        });
    AddTelemetry(
        g_index, pid, "2_0_11", "充电电流上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_c_cur, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_c_cur = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_c_cur rc:{0}", rc);
          }
          return rc;
        });
    AddTelemetry(
        g_index, pid, "2_0_11", "放电电流上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_dc_cur, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_dc_cur = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_dc_cur rc:{0}", rc);
          }
          return rc;
        });
    AddTelemetry(
        g_index, pid, "2_0_12", "电阻变化率上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_rc_ir, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_rc_ir = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_dc_cur rc:{0}", rc);
          }
          return rc;
        });
    AddTelemetry(
        g_index, pid, "2_0_13", "内阻均衡度上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_equ_ir, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_equ_ir = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_equ_ir rc:{0}", rc);
          }
          return rc;
        });
    AddTelemetry(
        g_index, pid, "2_0_14", "温度变化率上限", "float", "V",
        [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupThreshold(g_index).max_t_change, 1); },
        [&](string args) -> int {
          if (args.empty()) {
            return -10;
          }
          auto g_threshold = GetGroupThreshold(g_index);
          g_threshold.max_t_change = std::atof(args.c_str());
          int rc = SetGroupThreshold(g_index, g_threshold);
          if (rc != 0) {
            SPDLOG_ERROR("set group thredhold max_t_change rc:{0}", rc);
          }
          return rc;
        });
  }
}

void ConfigGroup::AddTelemetry(int groupId, string pid, string id, string name, string vtype, string unit,
                               function<shared_ptr<Metric>()> getter, function<int(string)> setter) {
  auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter, setter);
  auto g_telemetry = cfgTelemetrys_[groupId];
  g_telemetry->insert({id, telem});
  MetricManager::GetInstance().AddTelemetry(telem);
}

}  // namespace Config
}  // namespace Xbat