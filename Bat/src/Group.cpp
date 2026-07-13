#include <AlarmManager.h>
#include <ConfigGlobal.h>
#include <ConfigNorth.h>
#include <ConfigSystem.h>
#include <Group.h>
#include <HistoryDataManager.h>
#include <Monitor/MetricManager.h>
#include <Transfer/XbusManager.h>
#include <UtilString.h>
#include <UtilTime.h>
#include <spdlog/spdlog.h>
#include <ConfigLanguage.h>
#include <DischargeManager.h>
#include <thread>
#include <unistd.h>
#include <fcntl.h>
#include <RTestRecordManager.h>
#include "Capacity/DcManager.h"
#include "Capacity/CapacityCheck.h"

using namespace Xbat::Config;
using namespace Xbat::Util;
using namespace Xbat::Transfer;
using namespace std;
using defer = std::shared_ptr<void>;

namespace Xbat {

Group::Group(int index) : groupIndex_(index) {
  InitShm();
  groupIValue_ = INIT_DATA_VALUE;
  groupVValue_ = INIT_DATA_VALUE;
  groupVValueLast_ = INIT_DATA_VALUE;

  remainVolume_ = INIT_DATA_VALUE;
  remainTime_ = INIT_DATA_VALUE;
  chargeUpdateTime_ = 0;

  chargeStatus_ = GROUP_FULLCHARGE;
  chargeStatusLast_ = GROUP_FULLCHARGE;

  groupRun_ = true;
  collectRStatus_ = 0;
  RunThreadNum_ = 0;

  auto& config = ConfigGroup::GetInstance();
  groupInfo_ = config.GetGroupInfo(groupIndex_);
  groupParam_ = config.GetGroupParam(groupIndex_);
  groupThreshold_ = config.GetGroupThreshold(groupIndex_);

  collectTime_ = UtilTime::GetSystemTimeCount();

  sleepStatus_ = (SensorSleepStatus)ConfigNorth::GetInstance().GetSleepStatus();

  valuePushMax_ = ConfigGlobal::GetInstance().GetValuePushMax();
  int batNum = config.GetGroupBatNum(groupIndex_);
  //    SPDLOG_ERROR("group {0} init batNum{1}", index, batNum);
  for (int i = 0; i < batNum; i++) {
    auto [port, addr, rValue, allVolume, allTime, rInit] = config.GetGroupBattery(groupIndex_, i);
    if (port < 0 || port > XBAT_MAX_XBUS_NUM || addr <= 0 || addr > 255) {
      continue;
    }
    shared_ptr<Battery> bat = make_shared<Battery>(port, groupIndex_, addr, i + 1, rValue, groupInfo_.ir_bm,
                                                   valuePushMax_, allVolume, allTime, rInit);
    batterys_.push_back(bat);
  }
  ReadShm();
  // readd and init group i (i sensor)
  int iNum = config.GetGroupISensorNum(groupIndex_);
  for (int i = 0; i < iNum; i++) {
    auto data = config.GetGroupISensor(groupIndex_, i);
    int port = std::get<0>(data);
    int addr = std::get<1>(data) + 0x8000;
    if (port < 0 || port > XBAT_MAX_XBUS_NUM) {
      continue;
    }
    weak_ptr<Sensor> s;
    iSensors_.push_back({port, addr, s});
  }

  // readd and init group v (v sensor)
  int vNum = config.GetGroupVSensorNum(groupIndex_);
  for (int i = 0; i < vNum; i++) {
    auto data = config.GetGroupVSensor(groupIndex_, i);
    int port = std::get<0>(data);
    int addr = std::get<1>(data) + 0x9000;
    if (port < 0 || port > XBAT_MAX_XBUS_NUM) {
      continue;
    }
    weak_ptr<Sensor> s;
    vSensors_.push_back({port, addr, s});
  }

  //校验soc文件
  if (groupInfo_.soc_file != "" && access(groupInfo_.soc_file.c_str(), F_OK) == 0) {
    soc_ = make_shared<ConfigSOC>(groupInfo_.soc_file);
    string errMsg = "";
    if (!soc_->GetParseResult(errMsg)) {
      soc_ = nullptr;
    }
  } else {
    soc_ = nullptr;
  }

  InitTelemetry();
  SPDLOG_DEBUG("group_index:{0}", index);
  thread calThread(&Group::AverageCalLoop, this);
  calThread.detach();

  thread historyThread(&Group::HistoryLoop, this);
  historyThread.detach();
}

Group::~Group() {}

json Group::GetInfo(bool detail) {
  json js;
  js["group"] = groupIndex_;
  js["brand"] = groupInfo_.brand;
  js["model"] = groupInfo_.model;
  js["v_std"] = UtilString::FloatToString(groupInfo_.std_vol, 0);
  js["v_std_fc"] = UtilString::FloatToString(groupInfo_.std_fc_vol, 3);
  js["vol_std"] = UtilString::FloatToString(groupInfo_.std_cap, 0);
  js["i_range"] = UtilString::FloatToString(groupInfo_.cur_range, 1);
  js["v_range"] = UtilString::FloatToString(groupInfo_.vol_range, 1);
  js["r_base"] = UtilString::FloatToString(groupInfo_.ir_bm, 3);

  string xbus[XBAT_MAX_XBUS_NUM] = {"", "", "", ""};
  string i_index = "";
  string v_index = "";
  for (auto& item : iSensors_) {
    int port = std::get<0>(item);
    int addr = std::get<1>(item);
    js["i_port_index"] = port;

    if (i_index != "") i_index += ",";
    i_index += to_string(addr - 0x8000);
    if (port >= 0 && port < XBAT_MAX_XBUS_NUM) {
      xbus[port] = "XBUS" + to_string(port + 1);
    }
  }
  for (auto& item : vSensors_) {
    int port = std::get<0>(item);
    int addr = std::get<1>(item);
    js["v_port_index"] = port;

    if (v_index != "") v_index += ",";
    v_index += to_string(addr - 0x9000);
    if (port >= 0 && port < XBAT_MAX_XBUS_NUM) {
      xbus[port] = "XBUS" + to_string(port + 1);
    }
  }

  js["r_count"] = batterys_.size();
  js["i_count"] = iSensors_.size();
  js["v_count"] = vSensors_.size();
  if (iSensors_.empty()) {
    json nul;
    js["i_port_index"] = 0;
    js["i_index"] = nul;
  } else {
    js["i_index"] = i_index;
  }

  if (vSensors_.empty()) {
    json nul;
    js["v_port_index"] = 0;
    js["v_index"] = nul;
  } else {
    js["v_index"] = v_index;
    json nul;
    js["test"] = nul;
  }

  int rNum[XBAT_MAX_XBUS_NUM] = {0, 0, 0, 0};
  int rStartIndex[XBAT_MAX_XBUS_NUM] = {255, 255, 255, 255};
  for (auto bat : batterys_) {
    int port = bat->port_;
    int addr = bat->addr_;
    if (port >= 0 && port < XBAT_MAX_XBUS_NUM) {
      xbus[port] = "XBUS" + to_string(port + 1);
      rNum[port]++;
      rStartIndex[port] = addr < rStartIndex[port] ? addr : rStartIndex[port];
    }
  }

  if (detail) {
    int combineType = 0;
    json portList = json::array();
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
      if (xbus[i].size() > 0) {
        combineType |= 0x01 << i;
      }
      if (rNum[i] > 0) {
        json pJs;
        pJs["port"] = i;
        pJs["size"] = rNum[i];
        pJs["start_addr"] = rStartIndex[i];
        portList.push_back(pJs);
      }
    }
    js["port_list"] = portList;
    js["port_combine_type"] = combineType;
  } else {
    string typeStr = "";
    for (auto& s : xbus) {
      if (s.size() > 0) {
        if (typeStr.size()) {
          typeStr += "+";
        }
        typeStr += s;
      }
    }
    js["port_combine_type"] = typeStr;
  }

  if (groupInfo_.load_cur > 0.001) {
    js["i_load"] = groupInfo_.load_cur;
    js["soc_file"] = "group.xlsx";
  }

  return js;
}

json Group::GetParam() {
  json js;
  js["group"] = groupIndex_;
  js["plan_period"] = groupParam_.r_cycle;
  js["plan_time"] = groupParam_.r_time;
  js["pre_day"] = groupParam_.r_last_time > 0 ? groupParam_.r_last_time : 0;
  js["next_day"] = groupParam_.r_next_time;
  js["status"] = collectRStatus_;  //内阻采集状态

  string curStr = fmt::format("{:.{}f}", groupParam_.c_cur, 2);  //两位精度
  while (true) {
    int endPos = curStr.size() - 1;
    if (curStr[endPos] == '0' ) {
        curStr = curStr.substr(0, endPos);
    } else if (curStr[endPos] == '.') {
        curStr = curStr.substr(0, endPos);
        break;
    } else {
      break;
    }
  }

  js["condition_for_charge"] = curStr;
  js["period_dc"] = groupParam_.c_cycle;
  js["period_fc"] = groupParam_.fc_cycle;
  js["retry_count"] = groupParam_.try_cnt;

  float per = (float)collectRSuccessCount_ / (float)batterys_.size();
  string perStr = fmt::format("{:.{}f}", per, 2);  //两位精度

  js["r_collect_percent"] = perStr;  //内阻采集状态
  //假设
  js["r_collect_remain_time"] = (batterys_.size() - collectRSuccessCount_) * 3;  //内阻采集状态

  return js;
}

void Group::GetThreshold(string& threshold, json* js) {
  if (js != nullptr) {
      (*js)["group"] = groupIndex_;
      json nul;

      //校验值是否符号范围要求
      if (groupThreshold_.max_vol_isValid()) {
          (*js)["group_v_max"] = UtilString::FloatToString(groupThreshold_.max_vol, 3);
      } else {
          (*js)["group_v_max"] = nul;
      }
      if (groupThreshold_.min_vol_isValid()) {
          (*js)["group_v_min"] = UtilString::FloatToString(groupThreshold_.min_vol, 3);
      } else {
          (*js)["group_v_min"] = nul;
      }
      if (groupThreshold_.max_fc_vol_isValid()) {
          (*js)["v_fc_max"] = UtilString::FloatToString(groupThreshold_.max_fc_vol, 3);
      } else {
          (*js)["v_fc_max"] = nul;
      }
      if (groupThreshold_.min_fc_vol_isValid()) {
          (*js)["v_fc_min"] = UtilString::FloatToString(groupThreshold_.min_fc_vol, 3);
      } else {
          (*js)["v_fc_min"] = nul;
      }
      if (groupThreshold_.max_c_vol_isValid()) {
          (*js)["v_charge_max"] = UtilString::FloatToString(groupThreshold_.max_c_vol, 3);
      } else {
          (*js)["v_charge_max"] = nul;
      }
      if (groupThreshold_.min_dc_vol_isValid()) {
          (*js)["v_discharge_min"] = UtilString::FloatToString(groupThreshold_.min_dc_vol, 3);
      } else {
          (*js)["v_discharge_min"] = nul;
      }
      if (groupThreshold_.max_equ_vol_isValid()) {
          (*js)["v_equilibrium_max"] = UtilString::FloatToString(groupThreshold_.max_equ_vol, 3);
      } else {
          (*js)["v_equilibrium_max"] = nul;
      }
      if (groupThreshold_.max_temp_isValid()) {
          (*js)["t_max"] = UtilString::FloatToString(groupThreshold_.max_temp, 1);
      } else {
          (*js)["t_max"] = nul;
      }
      if (groupThreshold_.min_temp_isValid()) {
          (*js)["t_min"] = UtilString::FloatToString(groupThreshold_.min_temp, 1);
      } else {
          (*js)["t_min"] = nul;
      }
      if (groupThreshold_.max_c_cur_isValid()) {
          (*js)["i_charge_max"] = UtilString::FloatToString(groupThreshold_.max_c_cur, 1);
      } else {
          (*js)["i_charge_max"] = nul;
      }
      if (groupThreshold_.max_dc_cur_isValid()) {
          (*js)["i_discharge_max"] = UtilString::FloatToString(groupThreshold_.max_dc_cur, 1);
      } else {
          (*js)["i_discharge_max"] = nul;
      }
      if (groupThreshold_.max_rc_ir_isValid()) {
          (*js)["r_change_max"] = UtilString::FloatToString(groupThreshold_.max_rc_ir, 1);
      } else {
          (*js)["r_change_max"] = nul;
      }
      if (groupThreshold_.max_equ_ir_isValid()) {
          (*js)["r_equilibrium_max"] = UtilString::FloatToString(groupThreshold_.max_equ_ir, 2);
      } else {
          (*js)["r_equilibrium_max"] = nul;
      }
      if (groupThreshold_.max_t_change_isValid()) {
          (*js)["t_change_max"] = UtilString::FloatToString(groupThreshold_.max_t_change, 2);
      } else {
          if (XbusManager::GetInstance().GetXbus(0)->GetProtocol() >= SensorVersion::V_3_1) {
              (*js)["t_change_max"] = nul;
          } else {
              (*js)["t_change_max"] = 1;
          }

      }

  } else {
    threshold += to_string(groupIndex_ + 1) + ",";

      //校验值是否符号范围要求
      if (groupThreshold_.max_vol_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_vol, 3) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.min_vol_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.min_vol, 3) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.max_fc_vol_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_fc_vol, 3) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.min_fc_vol_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.min_fc_vol, 3) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.max_c_vol_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_c_vol, 3) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.min_dc_vol_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.min_dc_vol, 3) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.max_equ_vol_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_equ_vol, 3) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.max_temp_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_temp, 1) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.min_temp_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.min_temp, 1) + ",";
      } else {
          threshold += ",";
      }
      if (XbusManager::GetInstance().GetXbus(0)->GetProtocol() >= SensorVersion::V_3_1) {
          if (groupThreshold_.max_t_change_isValid()) {
              threshold += UtilString::FloatToString(groupThreshold_.max_t_change, 2) + ",";
          } else {
              threshold += ",";
          }
      }

      if (groupThreshold_.max_c_cur_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_c_cur, 1) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.max_dc_cur_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_dc_cur, 1) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.max_rc_ir_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_rc_ir, 1) + ",";
      } else {
          threshold += ",";
      }
      if (groupThreshold_.max_equ_ir_isValid()) {
          threshold += UtilString::FloatToString(groupThreshold_.max_equ_ir, 2) + "\n";
      } else {
          threshold += "\n";
      }
  }
}

json Group::GetData() {
  json js;
  json nl;
  js["group"] = groupIndex_;
  js["count"] = batterys_.size();

  if (iSensors_.empty()) {
    js["i_group"] = nl;
  } else {
    if (groupIValue_ > ERROR_DATA_VALUE + 1) {
      if(GROUP_FULLCHARGE == chargeStatus_ && groupIValue_ < 0  &&  groupIValue_ > groupInfo_.cur_range * -0.01){
        js["i_group"] = UtilString::FloatToString(0.01, 2);
      }else{
        js["i_group"] = UtilString::FloatToString(groupIValue_, 1);
      }
    } else {
      js["i_group"] = "NA";
    }
  }

  if (groupVValue_ > ERROR_DATA_VALUE + 1) {
    js["v_group"] = UtilString::FloatToString(groupVValue_, 3);
  } else {
    js["v_group"] = nl;
  }
  js["charge_status"] = chargeStatus_;
  if (soc_ != nullptr) {
    if (remainVolume_ >= 0) {
      js["remain_volume"] = remainVolume_;
    } else {
      js["remain_volume"] = "NA";
    }

    if (remainTime_ >= 0) {
      js["remain_discharge_time"] = remainTime_;
    } else {
      js["remain_discharge_time"] = "NA";
    }
  } else {
    js["remain_volume"] = "--";
    js["remain_discharge_time"] = "--";
  }
  return js;
}

// json Group::GetData() {
//   json js;
//   json nl;
//   js["group"] = groupIndex_;
//   js["count"] = batterys_.size();

//   if (iSensors_.empty()) {
//     js["i_group"] = nl;
//   } else {
//     if (groupIValue_ > ERROR_DATA_VALUE + 1) {
//       js["i_group"] = UtilString::FloatToString(groupIValue_, 1);
//     } else {
//       js["i_group"] = "NA";
//     }
//   }

//   if (groupVValue_ > ERROR_DATA_VALUE + 1) {
//     js["v_group"] = UtilString::FloatToString(groupVValue_, 3);
//   } else {
//     js["v_group"] = nl;
//   }
//   js["charge_status"] = chargeStatus_;
//   if (soc_ != nullptr) {
//     js["remain_volume"] = remainVolume_;
//     if (remainTime_ >= 0) {
//       js["remain_discharge_time"] = remainTime_;
//         if (groupIValue_ > ERROR_DATA_VALUE+1) {
//             js["i_group"] = UtilString::FloatToString(groupIValue_, 1);
//         } else {
//             js["i_group"] = "NA";
//         }
//     }

//     if (groupVValue_ > ERROR_DATA_VALUE+1) {
//         js["v_group"] = UtilString::FloatToString(groupVValue_, 3);
//     } else {
//         js["v_group"] = nl;
//     }
//     js["charge_status"] = chargeStatus_;
//     if (soc_ != nullptr) {
//         if (remainVolume_ >= 0) {
//             js["remain_volume"] = remainVolume_;
//         } else {
//             js["remain_volume"] = "NA";
//         }

//         if (remainTime_ >= 0) {
//             js["remain_discharge_time"] = remainTime_;
//         } else {
//             js["remain_discharge_time"] = "NA";
//         }
//     } else {
//       js["remain_discharge_time"] = "--";
//     }
//   } else {
//     js["remain_volume"] = "--";
//     js["remain_discharge_time"] = "--";
//   }
//   return js;
// }

tuple<int, float, float, int, int, int> Group::GetGroupData() {
  float tmp_gi = groupIValue_;
  if(GROUP_FULLCHARGE == chargeStatus_ && groupIValue_ < 0  &&  groupIValue_ > groupInfo_.cur_range * -0.01){
    tmp_gi = 0.01;
  }

  return {batterys_.size(), tmp_gi, groupVValue_, chargeStatus_, remainVolume_, remainTime_};
}

tuple<int, int, int, int, int, int> Group::GetAlarmData() {
  return {alarmStatus_[0], alarmStatus_[1], alarmStatus_[2], alarmStatus_[3], alarmStatus_[4], alarmStatus_[5]};
}

int Group::GetGroupAlarmStatus() {
  int status = 0;

  // Keep the bit order compatible with the V3.1 Modbus group alarm register:
  // bit0 group voltage high, bit1 group voltage low, bit2 charge current high,
  // bit3 discharge current high, bit4 voltage imbalance, bit5 resistance imbalance,
  // bit6 current sensor communication status, bit7 voltage sensor communication status.
  status |= (alarmStatus_[4] != 0 ? 1 : 0);
  status |= (alarmStatus_[5] != 0 ? 1 : 0) << 1;
  status |= (alarmStatus_[0] != 0 ? 1 : 0) << 2;
  status |= (alarmStatus_[1] != 0 ? 1 : 0) << 3;
  status |= (alarmStatus_[2] != 0 ? 1 : 0) << 4;
  status |= (alarmStatus_[3] != 0 ? 1 : 0) << 5;
  status |= (GetCurrentSensorAlarmStatus() != 0 ? 1 : 0) << 6;
  status |= (GetVoltageSensorAlarmStatus() != 0 ? 1 : 0) << 7;

  return status;
}

int Group::GetCurrentSensorAlarmStatus() {
  auto& alarmManager = AlarmManager::GetInstance();
  for (auto& item : iSensors_) {
    int port = std::get<0>(item);
    int addr = std::get<1>(item);
    if (alarmManager.GetAlarmSize(port, addr, ALARM_BAT_COMMUNICATION_EXCEPTION) > 0 ||
        alarmManager.GetAlarmSize(port, addr, ALARM_BAT_MEASURE_FAIL) > 0) {
      return 1;
    }
  }
  return 0;
}

int Group::GetVoltageSensorAlarmStatus() {
  auto& alarmManager = AlarmManager::GetInstance();
  for (auto& item : vSensors_) {
    int port = std::get<0>(item);
    int addr = std::get<1>(item);
    if (alarmManager.GetAlarmSize(port, addr, ALARM_BAT_COMMUNICATION_EXCEPTION) > 0 ||
        alarmManager.GetAlarmSize(port, addr, ALARM_BAT_MEASURE_FAIL) > 0) {
      return 1;
    }
  }
  return 0;
}

tuple<int, int, int, int, int, int, int, int> Group::GetGroupLimitData() {
  return {groupLimit_.v_max_index, groupLimit_.v_min_index,
          groupLimit_.t_max_index, groupLimit_.t_min_index,
          groupLimit_.r_max_index, groupLimit_.r_min_index,
          groupLimit_.v_avg_diff_mv, groupLimit_.v_range_mv};
}

int Group::GetGroupChargeStatus(){
  return chargeStatus_;
}

json Group::GetBatDataDetail(int num, int size, int addr,bool r_only) {
  json jsData;
  json jsList = json::array();
  int total = batterys_.size();
  jsData["total"] = total;
  jsData["soc_status"] = groupInfo_.load_cur > 0.01 ? 1 : 0;

  if (addr != 0) {
    if (addr > 0 && addr <= total) {
      jsList.push_back(batterys_[addr - 1]->GetInfo(r_only));
    }
    jsData["total"] = 1;
    jsData["list"] = jsList;
    return jsData;
  }

  int i = 0, start = 0;
  start = (num - 1) * size;
  for (auto& sensor : batterys_) {
    if (sensor) {
      i++;
      if (i > start) {
        if (jsList.size() >= size) {
          break;
        }
        jsList.push_back(sensor->GetInfo(r_only));
      }
    }
  }
  jsData["list"] = jsList;
  return jsData;
}

shared_ptr<Battery> Group::GetBattery(int index) {
  if (index > 0 && index <= batterys_.size()) {
    return batterys_[index - 1];
  }
  return nullptr;
}

int Group::GetBatteryIndex(int port, int addr) {
    for (auto bat : batterys_) {
        if (bat->port_ == port && bat->addr_ == addr) {
            return bat->batIndex_;
        }
    }
    return 0;
}

int Group::SetParam(int r_cycle, int r_time) {
//  std::unique_lock<mutex> lk(mtxGroupConfig_);
  groupParam_.r_cycle = r_cycle;
  groupParam_.r_time = r_time;
  if (r_cycle == 0) {
    groupParam_.r_next_time = 0;
  } else {
    groupParam_.r_next_time = UtilTime::GetTodayMorningCount() + groupParam_.r_cycle * 24 * 60 * 60 + r_time;
  }

  auto& configGroup = Config::ConfigGroup::GetInstance();
  configGroup.SetGroupParam(groupIndex_, groupParam_);
  configGroup.FileChange();
  configGroup.Save();
  return 0;
}

tuple<int, int> Group::GetRCollectParam(){
  return{groupParam_.r_cycle, groupParam_.r_time};
}

int Group::SetParam(float c_cur, float dc_cur, int c_cycle, int fc_cycle, int dc_cycle, int try_cnt) {
//  std::unique_lock<mutex> lk(mtxGroupConfig_);
  groupParam_.c_cur = c_cur;
  groupParam_.dc_cur = dc_cur;
  groupParam_.c_cycle = c_cycle;
  groupParam_.fc_cycle = fc_cycle;
  groupParam_.dc_cycle = dc_cycle;
  groupParam_.try_cnt = try_cnt;
  auto& configGroup = Config::ConfigGroup::GetInstance();
  configGroup.SetGroupParam(groupIndex_, groupParam_);
  configGroup.FileChange();
  configGroup.Save();
  return 0;
}

int Group::SetThreshold(Config::GroupThreshold& threshold) {
//  std::unique_lock<mutex> lk(mtxGroupConfig_);
  groupThreshold_ = threshold;
  auto& configGroup = Config::ConfigGroup::GetInstance();
  configGroup.SetGroupThreshold(groupIndex_, threshold);
  configGroup.FileChange();
  configGroup.Save();

    for (auto tele : mpTelemetry_) {
        std::shared_ptr<Metric> m = tele.second->GetterMetric();
        if (m != nullptr && tele.first[0] == '3') {
            MetricManager::GetInstance().AddMetric(m);
        }
    }

  return 0;
}



int Group::DelThreshold() {
//  std::unique_lock<mutex> lk(mtxGroupConfig_);
  auto& configGroup = Config::ConfigGroup::GetInstance();
  configGroup.DelGroupThreshold(groupIndex_);
  configGroup.FileChange();
  configGroup.Save();
  groupThreshold_ = configGroup.GetGroupThreshold(groupIndex_);
  //------ no user use mqtt
  // for (auto tele : mpTelemetry_) {
  //     std::shared_ptr<Metric> m = tele.second->GetterMetric();
  //     if (m != nullptr && tele.first[0] == '3') {
  //         MetricManager::GetInstance().AddMetric(m);
  //     }
  // }

  return 0;
}

shared_ptr<Sensor> Group::GetSensor(int port, int addr) {
  shared_ptr<Sensor> sensor;
  shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port);
  if (xbus) {
    sensor = xbus->GetSensor(addr);
    if (sensor) {
      sensor->AddTrans(groupIndex_, std::dynamic_pointer_cast<Transaction>(shared_from_this()));
      //设置量程
      int rc = 0;
      if (addr > 0x9000) {
        rc = sensor->SetSensorRange(groupInfo_.vol_range);
      } else if (addr > 0x8000) {
        rc = sensor->SetSensorRange(groupInfo_.cur_range);
      }
      if (rc != 0) {
        SPDLOG_ERROR("SetSensorRange error, port:{0}, addr:{1}, group:{2}, rc:{3}", port, addr, groupIndex_, rc);
      }
    }
  }
  return sensor;
}

void Group::SaveAllBatRValue() {
  auto& config = ConfigGroup::GetInstance();
  int index = 0;
  for (auto bat : batterys_) {
    if (!groupRun_) return;
    config.SetRSensorRValue(groupIndex_, index, bat->rValue_);
    index++;
  }
  config.FileChange();
  config.Save();
}

int Group::GetStartBat() { return startBat; }
void Group::SetStartBat(int batIdx) { startBat = batIdx; }
int Group::GetBatsSize(){ return batterys_.size();}

int Group::GetGroupIndex(){ return groupIndex_;}

float Group::GetStdV(){
        return groupInfo_.std_vol;
}

  // int iNum = config.GetGroupISensorNum(groupIndex_);
  // for (int i = 0; i < iNum; i++) {
  //   auto data = config.GetGroupISensor(groupIndex_, i);
  //   int port = std::get<0>(data);
  //   int addr = std::get<1>(data) + 0x8000;
  //   if (port < 0 || port > XBAT_MAX_XBUS_NUM) {
  //     continue;
  //   }
  //   weak_ptr<Sensor> s;
  //   iSensors_.push_back({port, addr, s});
  // }


float Group::CaliAi(int type, float value){
    auto& config = ConfigGroup::GetInstance();
    float current_ai = Capacity::Tool::MeasureCurrentAi(groupIndex_);
    switch(type){
      case 0:
        config.SetAiCaliParam(groupIndex_,1,value - current_ai);
      break;
      case 1:
        config.SetAiCaliParam(groupIndex_,1,0);
      break;
      case 2:
        {
          auto[kk, bb] = config.GetAiCaliParam(groupIndex_);
          float k =( value - bb) / current_ai;
          config.SetAiCaliParam(groupIndex_,k,bb);
        }
      break;
      default:
        break;
    }
    current_ai = Capacity::Tool::MeasureCurrentAi(groupIndex_);
    return current_ai;
}

tuple<float, float> Group::GetAiCaliParam(){
  return ConfigGroup::GetInstance().GetAiCaliParam(groupIndex_);
}

void Group::Start() {
  // for (auto& item : iSensors_) {
  //   auto s = std::get<2>(item).lock();
  //   if (!s) {
  //     int port = std::get<0>(item);
  //     int addr = std::get<1>(item);
  //     SPDLOG_ERROR("------ before i sensor GetSensor");
  //     std::get<2>(item) = GetSensor(port, addr);
  // }
  // }
  // for (auto& item : vSensors_) {
  //   auto s = std::get<2>(item).lock();
  //   if (!s) {
  //     int port = std::get<0>(item);
  //     int addr = std::get<1>(item);
  //     std::get<2>(item) = GetSensor(port, addr);
  //   }
  // }

  for (auto bat : batterys_) {
    bat->Start();
  }
  //    long ts = UtilTime::GetMillisecond();
  //    long te = UtilTime::GetMillisecond();
  //    cout<<"start ustime:"<<te - ts<<endl;
}

void Group::Stop() {
  groupRun_ = false;
  while (RunThreadNum_ > 0) {
    std::this_thread::sleep_for(20ms);
    continue;
  }
  for (auto bat : batterys_) {
    bat->Stop();
  }

  for (auto tele : mpTelemetry_) {
    MetricManager::GetInstance().DelTelemetry(tele.second);
  }
}

bool Group::ContainPort(int port) {
  for (auto& item : iSensors_) {
    int p = std::get<0>(item);
    if (p == port) return true;
  }

  for (auto& item : vSensors_) {
    int p = std::get<0>(item);
    if (p == port) return true;
  }

  for (auto bat : batterys_) {
    if (bat->port_ == port) return true;
  }
  return false;
}

int Group::Invalidate(int mod) {
  for (auto tele : mpTelemetry_) {
    std::shared_ptr<Metric> m = nullptr;
    if (mod == 0) {
      m = tele.second->GetterMetric(valuePushMax_);
    } else {
      m = tele.second->GetterMetric();
    }
    if (m != nullptr) {
      MetricManager::GetInstance().AddMetric(m);
    }
  }

  if (mod == 1) {
    for (auto bat : batterys_) {
      bat->Invalidate(1);
    }
  }
  return 0;
}

void Group::InitTelemetry() {
  string pid = "project_root";
  auto telem =
      std::make_shared<Telemetry>(pid, "0_" + to_string(groupIndex_ + 1), "Bat-Group" + to_string(groupIndex_ + 1),
              [&]() -> shared_ptr<Metric> {
                  return make_shared<Metric>(1);
      });
  telem->SetBordType("2.4.9.1.1.3.7");
  mpTelemetry_["0_" + to_string(groupIndex_ + 1)] = telem;

  MetricManager::GetInstance().AddTelemetry(telem);  //跟节点

  pid = "0_" + to_string(groupIndex_ + 1);
  AddTelemetry(pid, "1_0_1", "内阻模块数量", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>((int)batterys_.size(), 1); });
  AddTelemetry(pid, "1_0_2", "组电压", "float", "V", [&]() -> shared_ptr<Metric> {
    if (groupVValue_ > ERROR_DATA_VALUE + 1) {
      return make_shared<Metric>(groupVValue_, 1);
    }
    return make_shared<Metric>(groupVValue_, 30);
  });
  AddTelemetry(pid, "1_0_3", "组电流", "float", "A", [&]() -> shared_ptr<Metric> {
    if (groupIValue_ > ERROR_DATA_VALUE + 1) {
      if(GROUP_FULLCHARGE == chargeStatus_ && groupIValue_ < 0  &&  groupIValue_ > groupInfo_.cur_range * -0.01){
        float tmp_gi = 0.01;
        return make_shared<Metric>(tmp_gi, 1);
      }else{
        return make_shared<Metric>(groupIValue_, 1);
      }
    }
    return make_shared<Metric>(groupIValue_, 30);
  });
  AddTelemetry(pid, "1_0_4", "剩余容量", "float", "%",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(remainVolume_, 1); });
  AddTelemetry(pid, "1_0_5", "剩余时间", "int", "min",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(remainTime_, 1); });
  AddTelemetry(pid, "2_0_1", "充电电流过高", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[0], 1); });
  AddTelemetry(pid, "2_0_2", "放电电流过高", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[1], 1); });
  AddTelemetry(pid, "2_0_3", "电压不均", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[2], 1); });
  AddTelemetry(pid, "2_0_4", "内阻不均", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[3], 1); });

  AddTelemetry(pid, "1_0_6", "单体电压最高的电池编号", "int", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.v_max_index, groupLimit_.v_max_index == -9999 ? 30 : 1);
  });
  AddTelemetry(pid, "1_0_7", "单体电压最低的电池编号", "int", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.v_min_index, groupLimit_.v_min_index == -9999 ? 30 : 1);
  });
  AddTelemetry(pid, "1_0_8", "电池温度最高的电池编号", "int", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.t_max_index, groupLimit_.t_max_index == -9999 ? 30 : 1);
  });
  AddTelemetry(pid, "1_0_9", "电池温度最低的电池编号", "int", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.t_min_index, groupLimit_.t_min_index == -9999 ? 30 : 1);
  });
  AddTelemetry(pid, "1_0_10", "电池内阻值最高电池编号", "int", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.r_max_index, groupLimit_.r_max_index == -9999 ? 30 : 1);
  });
  AddTelemetry(pid, "1_0_11", "电池内阻值最低电池编号", "int", "", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.r_min_index, groupLimit_.r_min_index == -9999 ? 30 : 1);
  });
  AddTelemetry(pid, "1_0_12", "组内电池电压均差值", "int", "mV", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.v_avg_diff_mv, groupLimit_.v_avg_diff_mv == -9999 ? 30 : 1);
  });
  AddTelemetry(pid, "1_0_13", "组内电池电压极差值", "int", "mV", [&]() -> shared_ptr<Metric> {
    return make_shared<Metric>(groupLimit_.v_range_mv, groupLimit_.v_range_mv == -9999 ? 30 : 1);
  });

  AddTelemetry(pid, "2_0_5", "组电压过高", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[4], 1); });
  AddTelemetry(pid, "2_0_6", "组电压过低", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(alarmStatus_[5], 1); });
  AddTelemetry(pid, "2_0_7", "组告警", "int", "",
               [&]() -> shared_ptr<Metric> { return make_shared<Metric>(GetGroupAlarmStatus(), 1); });

  auto SaveThresholdConfig = [&] () {
      auto& configGroup = Config::ConfigGroup::GetInstance();
      configGroup.SetGroupThreshold(groupIndex_, groupThreshold_);
      configGroup.FileChange();
      configGroup.Save();
  };
    AddTelemetry(pid, "3_0_1", "组电压上限", "float", "v",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_vol, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_vol = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_2", "组电压下限", "float", "v",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_vol, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.min_vol = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_3", "浮充电压上限", "float", "v",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_fc_vol, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_fc_vol = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_4", "浮充电压下限", "float", "v",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_fc_vol, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.min_fc_vol = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_5", "充电电压上限", "float", "v",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_c_vol, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_c_vol = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_6", "放电电压下限", "float", "v",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_dc_vol, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.min_dc_vol = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_7", "电压均衡度门限", "float", "v",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_equ_vol, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_equ_vol = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_8", "温度上限", "float", "℃",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_temp, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_temp = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_9", "温度下限", "float", "℃",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.min_temp, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.min_temp = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_10", "充电电流上限", "float", "A",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_c_cur, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_c_cur = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_11", "放电电流上限", "float", "A",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_dc_cur, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_dc_cur = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_12", "电阻变化率上限", "float", "%",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_rc_ir, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_rc_ir = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_13", "内阻均衡度上限", "float", "mΩ",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_equ_ir, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_equ_ir = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
    AddTelemetry(pid, "3_0_14", "温度变化率上限", "float", "℃/S",
                 [&]() -> shared_ptr<Metric> { return make_shared<Metric>(groupThreshold_.max_t_change, 1); },
                 [&](string args) -> int {
                     Config::GroupThreshold threshold = groupThreshold_;
                     threshold.max_t_change = atof(args.c_str());
                     if (threshold.CheckGroupThreshold()) {
                         groupThreshold_ = threshold;
                         SaveThresholdConfig();
                         return 0;
                     } else {
                         return -1;
                     }
    });
  AddTelemetry(
      pid, "3_0_15", "手动测试内阻", "int", "", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(0, 1); },
      [&](string args) -> int {
        string errMsg = "";
        int rc = MeasureAllR(1, errMsg);
        if (rc != 0) {
          SPDLOG_ERROR("MeasureAllR error {0}", errMsg.c_str());
        }
        return rc;
      });

      if(0 == access("/proc/net/can",F_OK)){
        if(0 ==groupIndex_ || 1 == groupIndex_){
          Capacity::CapacityCheck::GetInstance().InitCapTelemetry(groupIndex_);
        }
      }
}

void Group::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                         function<shared_ptr<Metric>()> getter) {
  auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter);
  mpTelemetry_[id] = telem;
  MetricManager::GetInstance().AddTelemetry(telem);
}

void Group::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                         function<shared_ptr<Metric>()> getter, function<int(string)> setter) {
  auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter, setter);
  mpTelemetry_[id] = telem;
  MetricManager::GetInstance().AddTelemetry(telem);
}

int Group::MeasureAllR(int isAuto, string& errMsg, const bool web, const string &lg) {
  auto &language = ConfigLanguage::GetInstance();
  if (collectRStatus_ != 0) {
    // errMsg = "正在内阻测试中，采集失败";
    if(true == web){
      errMsg = language.Get(lg,"R_MEASUREING") + language.Get(lg, "COLLECT_F");
    }else{
      errMsg = language.Get("R_MEASUREING") + language.Get("COLLECT_F");
    }
    return -1;
  }
  if (sleepStatus_ == SensorSleepStatus::SENSOR_SLEEP) {
    // errMsg = "休眠状态中，采集失败";
    if(true == web){
      errMsg = language.Get(lg,"SLEEPING") + language.Get(lg,"COLLECT_F");
    }else{
      errMsg = language.Get("SLEEPING") + language.Get("COLLECT_F");
    }
    return -2;
  }
  int curTime = UtilTime::GetSystemTimeCount();
  if (curTime - groupParam_.r_last_time < 120) {
    SPDLOG_ERROR("MeasureAllR error CurTime:{0} lastTime:{1} count:{2}", curTime, groupParam_.r_last_time,
                 curTime - groupParam_.r_last_time);
    // errMsg = "距离上一次采集时间小于120s，采集失败";
    if(true == web){
      errMsg = language.Get(lg,"TIME_SLOT_TOO_SMALL") + language.Get(lg, "COLLECT_F");
    }else{
      errMsg = language.Get("TIME_SLOT_TOO_SMALL") + language.Get("COLLECT_F");
    }
    return -3;
  }
  auto& aMng = AlarmManager::GetInstance();
  for (auto bat : batterys_) {  //当存在蓄电池温度超30时，不进行内阻测试
    if (!groupRun_) return -4;

    if (bat->tValue_ > 40) {
      // errMsg = "模块温度大于40℃，采集失败";
      if(true == web){
        errMsg = language.Get(lg, "MOD_TEMP_H") + language.Get(lg, "COLLECT_F");
      }else{
        errMsg = language.Get("MOD_TEMP_H") + language.Get("COLLECT_F");
      }
      return -5;
    }

    if (aMng.GetAlarmSize(bat->port_, bat->addr_, ALARM_T_BATTERY_TOO_LARGE) > 0 ||
        aMng.GetAlarmSize(bat->port_, bat->addr_, ALARM_T_BATTERY_TOO_SMALL) > 0) {
      // errMsg = "模块温度告警，采集失败";
      if(true == web){
        errMsg = language.Get(lg,"MOD_TEMP_ALARM") + language.Get(lg,"COLLECT_F");
      }else{
        errMsg = language.Get("MOD_TEMP_ALARM") + language.Get("COLLECT_F");
      }
      return -6;
    }
  }
  if (chargeStatus_ != GROUP_FULLCHARGE) {  //非放电状态
    // errMsg = "非浮充状态，采集失败";
      if(true == web){
        errMsg = language.Get(lg,"NOT_FLOAT_CHARGE") + language.Get(lg,"COLLECT_F");
      }else{
        errMsg = language.Get("NOT_FLOAT_CHARGE") + language.Get("COLLECT_F");
      }
    return -7;
  }

  groupParam_.r_last_time = UtilTime::GetSystemTimeCount();
  collectRStatus_ = isAuto;
  auto& config = ConfigGroup::GetInstance();
  config.SetGroupParam(groupIndex_, groupParam_);
  config.FileChange();
  config.Save();
  return 0;
}

void Group::CalGroupI() {
  float iMsValue = INIT_DATA_VALUE;
  auto& aMng = AlarmManager::GetInstance();
  int c1 =0;
  int c2 =0;
  for (auto& item : iSensors_) {
    if (!groupRun_) return;
    int port = std::get<0>(item);
    int addr = std::get<1>(item);
    auto sensor = std::get<2>(item).lock();
    if (!sensor) {
      sensor = GetSensor(port, addr);
      if (sensor) {
        std::get<2>(item) = sensor;
      }
    }
    if (sensor) {
      float v = sensor->GetValueI();
      int mt = sensor->GetLastMsTime();

      if (mt < 0 || (mt < collectTime_ && collectTime_ - mt > 10)) {
        return;  //存在模块未采集，不计算电流
      }
      if (v <= ERROR_DATA_VALUE) {
        if (sensor->GetOnlineStatus() == 0) {  //模块通讯中断
          auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, 0, ALARM_BAT_COMMUNICATION_EXCEPTION, 0);
          aMng.AddAlarm(alarm);
        } else if (mt > 0) {  //模块与传感器连接异常
          auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, 0, ALARM_BAT_MEASURE_FAIL, 0);
          aMng.AddAlarm(alarm);
          aMng.ResAlarm(port, addr, ALARM_BAT_COMMUNICATION_EXCEPTION);
        }
      } else {
        aMng.ResAlarm(port, addr, ALARM_BAT_COMMUNICATION_EXCEPTION);
        aMng.ResAlarm(port, addr, ALARM_BAT_MEASURE_FAIL);

        if (iMsValue == INIT_DATA_VALUE) {
          iMsValue = v;
        } else {
          iMsValue += v;
        }
      }
    }
  }
  if(0 == access("/proc/net/can",F_OK)){
    auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
    c1 = aa;
    c2 = bb;
  }
  // float ai = Capacity::Tool::MeasureCurrentAi(groupIndex_);
  // SPDLOG_DEBUG(" ++++++ group_i_test_0 i_group  group:{0}  groupi:{1}  i_sensor:{2} ai:{3}",groupIndex_, groupIValue_, iMsValue, ai);
  // if((c1 + c2 > 0)&& (false == Capacity::DcManager::GetInstance().GetRspAlarm())&&( 0 == groupIndex_ || 1 == groupIndex_ )){
  if((c1 + c2 > 0) && ( 0 == groupIndex_ || 1 == groupIndex_ )){
    groupIValue_ = Capacity::Tool::MeasureCurrentAi(groupIndex_);
    groupILoad_ = iMsValue;
    // SPDLOG_DEBUG(" ++++++ group_i_test i_group  group:{0}  i_ai:{1}  i_sensor:{2}",groupIndex_, groupIValue_, iMsValue);
  }else{
    groupIValue_ = iMsValue;
  }
}

void Group::CalGroupV() {
  auto& aMng = AlarmManager::GetInstance();

  float vMsValue = INIT_DATA_VALUE;
  for (auto& i : vSensors_) {
    if (!groupRun_) return;
    int port = std::get<0>(i);
    int addr = std::get<1>(i);
    auto sensor = std::get<2>(i).lock();
    if (!sensor) {
      sensor = GetSensor(port, addr);
      if (sensor) {
        std::get<2>(i) = sensor;
      }
    }
    if (sensor) {
      float v = sensor->GetValueGV();  //根据不同返回值判断模块不同告警
      int mt = sensor->GetLastMsTime();
      if (mt == 0 || (mt < collectTime_ && collectTime_ - mt > 10)) {
        return;  //存在模块未采集，不计算电压
      }
      if (v <= ERROR_DATA_VALUE + 1) {
        if (sensor->GetOnlineStatus() == 0) {  //模块通讯中断
          auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, 0, ALARM_BAT_COMMUNICATION_EXCEPTION, 0);
          aMng.AddAlarm(alarm);
        } else if (mt > 0) {  //模块与传感器连接异常
          auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, 0, ALARM_BAT_MEASURE_FAIL, 0);
          aMng.AddAlarm(alarm);
          aMng.ResAlarm(port, addr, ALARM_BAT_COMMUNICATION_EXCEPTION);
        }
      } else {
        aMng.ResAlarm(port, addr, ALARM_BAT_COMMUNICATION_EXCEPTION);
        aMng.ResAlarm(port, addr, ALARM_BAT_MEASURE_FAIL);
        if (vMsValue <= ERROR_DATA_VALUE + 1) {
          vMsValue = v;
        } else {
          vMsValue += v;
        }
      }
    }
  }
  if (!vSensors_.empty()) {
    groupVValue_ = vMsValue;
    return;
  }

  float vSumValue = ERROR_DATA_VALUE;
  for (auto bat : batterys_) {
    if (bat == nullptr) {
      continue;
    }

    if (bat->lastMeasureTime_ == 0 && bat->GetSensor() != nullptr) {
      return;  //存在模块未采集，不计算电压
    }

    if (bat->vValue_ > ERROR_DATA_VALUE + 1) {
        if (vSumValue < 0) {
            vSumValue = bat->vValue_;
        } else {
            vSumValue += bat->vValue_;
        }
    }
  }
  groupVValue_ = vSumValue;
}

void Group::CalAverage(bool allCal) {
  //计算均值：
  //// 方法一：计算是否在同一轮采集中
  ///如果全部模块的采集时间都大于当前采集时间点，认为是属于一轮采集已经完成 /
  ///如一部分大于，另一部分小于，则判断小于的部分与当前时间点的差值，小于阀值则认为可以计算（暂定阀值10s）
  //// 方法二：当采集时间点变更时，触发一次计算
  //方法三：先计算采集时间都大于当前采集时间点的模块，当采集时间点变更时，触发一次全部模块计算(当前采用方法)
  int rCount = 0;
  float vSumValue = 0;
  float rSumValue = 0;
  list<shared_ptr<Battery>> vList;
  list<shared_ptr<Battery>> rList;
  int index = 0;
  int rSuccess = 0;
  for (auto bat : batterys_) {
    if (!groupRun_) return;

    auto [v, t, r, vTime, rTime, rUpdate, tRate] = bat->GetMeasureData();

    if (v > ERROR_DATA_VALUE + 1) {
      if (allCal) {  //计算全部模块
        vSumValue += v;
        vList.push_back(bat);
      } else if (vTime >= collectTime_) {  //根据实际采集时间，大于采集点的值，才使用计算
        vSumValue += v;
        vList.push_back(bat);
      }
    }

    if (rTime >= groupParam_.r_last_time ||
        bat->GetSensor() == nullptr) {  //电池没有对应的内阻模块（重新编址后模块数量发生变化）
        rCount++;                         //计算本轮采集周期内已采集的内阻数
        if( nullptr != bat->GetSensor()){
          if(0 == bat->GetSensor()->GetRTestRet()){
            rSuccess ++;
          }
        }
    }
    if (r > ERROR_DATA_VALUE + 1) {
      rSumValue += r;
      rList.push_back(bat);
    }
    if (rUpdate && collectRStatus_ == 0) {  //如果有单独采集测试或校准后的内阻值，直接保存到文件中
      auto& config = ConfigGroup::GetInstance();
      config.SetRSensorRValue(groupIndex_, index, r);
      config.FileChange();
      config.Save();
    }
    index++;
  }

  collectRSuccessCount_ = rSuccess;
  //如果当前处于内阻测试状态，并且所有内阻已经测试完毕，将数据保存文件
  if (rCount == batterys_.size()) {
    if (collectRStatus_ != 0) {
      collectRStatus_ = 0;
      SaveAllBatRValue();
      //add r_test_record
      RTestRecode rcd(groupIndex_, groupParam_.r_last_time, rCount,collectRSuccessCount_, rCount-collectRSuccessCount_);
      SPDLOG_DEBUG("+++++++++ r_test_record group:{0}  last:{1} size:{2} succes:{3} failure:{4}",
          groupIndex_, groupParam_.r_last_time, rCount,collectRSuccessCount_, rCount-collectRSuccessCount_);
      RTestRecordManager::GetInstance().InsertRecord(rcd);
    }
  }

  //计算电压均值，并更新到蓄电池模块中
  if (!vList.empty()) {
    float vAvg = vSumValue / vList.size();
    for (auto bat : vList) {
      bat->vEquilibrium_ = bat->vValue_ - vAvg;
    }
  }

  //计算内阻均值，并更新到蓄电池模块中
  if (!rList.empty()) {
    float rAvg = rSumValue / rList.size();
    for (auto bat : rList) {
      bat->rEquilibrium_ = bat->rValue_ - rAvg;
    }
  }
}

// bool Group::CalNextMesTime() {  //计算下次采集时间
//   if (sleepStatus_ == SensorSleepStatus::SENSOR_SLEEP) {
//     return false;  //休眠状态，不更时间
//   }
//   auto& mgr = DischargeManager::GetInstance();
//   static ChargeStatus last_stat = ChargeStatus::GROUP_FULLCHARGE;

//   //计算下一次采集时间，根据不同状态
//   int cycle = 0;
//   cycle = groupParam_.c_cycle;
//   SPDLOG_INFO("------cap CalNextMesTime");
//   auto cap_charge_status = Capacity::CapacityCheck::GetInstance().GetCheckInfo(groupIndex_).charge_status;
//   if(0 == collectRStatus_){
//     if (groupIValue_ >= groupParam_.c_cur) {  // chargeing
//       cycle = groupParam_.c_cycle;
//       chargeStatus_ = (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: GROUP_CHARGE;
//     } else if ((groupIValue_ < groupParam_.c_cur && groupIValue_ > groupParam_.dc_cur) ||
//               groupIValue_ <= ERROR_DATA_VALUE) {  // full charge
//       cycle = groupParam_.fc_cycle;
//       chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: GROUP_FULLCHARGE;
//     } else {  // discharge
//       chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: GROUP_DISCHARGE;
//       cycle = groupParam_.dc_cycle;
//     }

//     // float current_ai = Capacity::Tool::MeasureCurrentAi(groupIndex_);
//     // float v_top = groupInfo_.std_vol > 6 ? 13.5 : 2.2;
//     // float v_button = groupInfo_.std_vol > 6 ? 13 : 2.16;
//     // int b_size = batterys_.size();
//     // if ((groupVValue_ > ERROR_DATA_VALUE + 1) && (groupVValueLast_ > ERROR_DATA_VALUE + 1) ) {
//     //   // float v_level = groupVValue_ / b_size;
//     //   // float v_level_last = groupVValueLast_ / b_size;
//     //   // if ((v_level_last > v_top) &&(v_level < v_button)){
//     //   //       chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: ChargeStatus::GROUP_OFFLINE;
//     //   // }

//     //   float v_level = groupVValue_ / b_size;
//     //   float v_level_last = groupVValueLast_ / b_size;
//     //   if ( fabs(groupIValue_) < 5 && v_level - v_level_last < -0.1f && last_stat < ChargeStatus::GROUP_R_TEST){
//     //         SPDLOG_INFO("offline_catch v_last:{0}  v_cur:{1} cStatus:{2}  lastStat:{3}", v_level_last, v_level, chargeStatus_, last_stat);
//     //         chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: ChargeStatus::GROUP_OFFLINE;
//     //   }
//     // }
//   }else{
//         chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: ChargeStatus::GROUP_R_TEST;
//   }
//   // static int last_time = 0;
//   auto curTime = UtilTime::GetSystemTimeCount();

//   // if((chargeStatus_ !=  ChargeStatus::GROUP_OFFLINE) && (0 ==  curTime % 10) && (curTime != last_time)){
//   //   groupVValueLast_ = groupVValue_;
//   //   last_time = curTime;
//   //   last_stat = chargeStatus_;
//   // }

//   //判断是否离线    groupVValue_  groupIValue_
//         // CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
//   // auto curTime = UtilTime::GetSystemTimeCount();
//   // auto &cc = CapacityCheck::GetInstance().GetCheckInfo()
//   // auto cap_charge_status = Capacity::CapacityCheck::GetInstance().GetCheckInfo(groupIndex_).charge_status;
//   // //如果有核容,要以核容为准.
//   // if(cap_charge_status > ChargeStatus::GROUP_R_TEST){
//   //   chargeStatus_ = cap_charge_status;
//   // }

//   //test charge discharge switch
//   // static int last_time = 0;
//   // if(curTime != last_time && curTime % 30 == 0){
//   //   if(GROUP_FULLCHARGE == chargeStatus_){
//   //     chargeStatus_ = GROUP_DISCHARGE;
//   //     SPDLOG_DEBUG("---group:{0} charge_switch charge -> discharge", groupIndex_);
//   //     }else{
//   //       chargeStatus_ = GROUP_FULLCHARGE;
//   //       SPDLOG_DEBUG("---group:{0} charge_switch discharge -> charge", groupIndex_);
//   //     }
//   //     last_time = curTime;
//   // }

//   if (curTime - collectTime_ >= cycle || collectTime_ > curTime) {  //修改时间后，且时间是往前修改，立即更新采集时间
//     CalAverage(true);
//     collectTime_ = curTime;
//   }

//   int groupRCycle = groupParam_.r_cycle * 86400;
//   if (groupParam_.r_next_time > 0) {  //开启内阻定期采集
//     //修改时间后，且时间是往前修改,导致上次采集时间大于当前时间，重置内阻采集时间
//     if (groupParam_.r_last_time > curTime) {
//       groupParam_.r_last_time = 0;
//       groupParam_.r_next_time =
//           UtilTime::GetTodayMorningCount() + groupRCycle + groupParam_.r_time;
//       auto& config = ConfigGroup::GetInstance();
//       config.SetGroupParam(groupIndex_, groupParam_);
//       config.FileChange();
//       config.Save();
//       collectRStatus_ = 0;
//     }

//     //更新下一次采集时间
//     if (curTime > groupParam_.r_next_time) {
//       if (groupParam_.r_last_time == 0) {
//         groupParam_.r_last_time = -1;
//       }
//       groupParam_.r_next_time = groupParam_.r_next_time + groupRCycle;
//       auto& config = ConfigGroup::GetInstance();
//       config.SetGroupParam(groupIndex_, groupParam_);
//       config.FileChange();
//       config.Save();
//     }

//     // MeasureAllR中如果不满足条件可以执行内阻测试，将不会修改r_last_time，线程继续尝试，直至满足条件进行自动内阻测试
//     //下一次采集时间和上一次采集时间差值大于一个周期，满足条件启动内阻自动测试
//     if (groupParam_.r_last_time > 0 && groupParam_.r_next_time - groupParam_.r_last_time > groupRCycle) {
//       if (groupParam_.r_next_time - curTime < groupRCycle) {
//         string errMsg;
//         MeasureAllR(2, errMsg);
//         SPDLOG_DEBUG("MeasureAllR {0}", errMsg.c_str());
//       }
//     }

//     if (groupParam_.r_last_time < 0) {  //没有上一次采集时间，但已经过了周期。满足条件启动内阻自动测试
//       string errMsg;
//       MeasureAllR(2, errMsg);
//       SPDLOG_DEBUG("MeasureAllR {0}", errMsg.c_str());
//     }
//   }
//   static int last_depth = -1;
//   int depth = nullptr == soc_ ? remainVolume_ : 100 - remainVolume_;

//   if(true == mgr.hasHalfDischarge(groupIndex_) && last_depth != depth) {
//       last_depth = depth;
//       mgr.dischargeUpdate(groupIndex_, 0, depth);
//   }
// //dischargeStatus
//   if(chargeStatus_ != chargeStatusLast_){
//     if(GROUP_DISCHARGE == chargeStatus_){
//         // charge_changed = true;
//         mgr.dischargeStart(groupIndex_, depth);
//       //discharge start
//     }else{
//         mgr.dischargeUpdate(groupIndex_, UtilTime::GetSystemTimeCount(), depth);
//         last_depth = -1;
//       //discharge end
//     }
//     chargeStatusLast_ = chargeStatus_;
//   }
// //DischargeRecord
//   return true;
// }


bool Group::CalNextMesTime() {  //计算下次采集时间
  if (sleepStatus_ == SensorSleepStatus::SENSOR_SLEEP) {
    return false;  //休眠状态，不更时间
  }
  auto& mgr = DischargeManager::GetInstance();
  static ChargeStatus last_stat = ChargeStatus::GROUP_FULLCHARGE;

  //计算下一次采集时间，根据不同状态
  int cycle = 0;
  cycle = groupParam_.c_cycle;
  auto[aa,bb] = Capacity::DcManager::GetInstance().GetDcCount();
  int dc_cc = aa + bb;
  if(dc_cc > 0){
  auto cap_charge_status = Capacity::CapacityCheck::GetInstance().GetCheckInfo(groupIndex_).charge_status;
  if(0 == collectRStatus_){
    if (groupIValue_ >= groupParam_.c_cur) {  // chargeing
      cycle = groupParam_.c_cycle;
      chargeStatus_ = (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: GROUP_CHARGE;
    } else if ((groupIValue_ < groupParam_.c_cur && groupIValue_ > groupParam_.dc_cur) ||
              groupIValue_ < ERROR_DATA_VALUE) {  // full charge
      cycle = groupParam_.fc_cycle;
      chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: GROUP_FULLCHARGE;
    } else {  // discharge
      chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: GROUP_DISCHARGE;
      cycle = groupParam_.dc_cycle;
    }
  }else{
        chargeStatus_ =  (cap_charge_status > ChargeStatus::GROUP_R_TEST) ? cap_charge_status: ChargeStatus::GROUP_R_TEST;
  }
  }else{
  if(0 == collectRStatus_){
    if (groupIValue_ >= groupParam_.c_cur) {  // chargeing
      cycle = groupParam_.c_cycle;
      chargeStatus_ =  GROUP_CHARGE;
    } else if ((groupIValue_ < groupParam_.c_cur && groupIValue_ > groupParam_.dc_cur) ||
              groupIValue_ < ERROR_DATA_VALUE) {  // full charge
      cycle = groupParam_.fc_cycle;
      chargeStatus_ =  GROUP_FULLCHARGE;
    } else {  // discharge
      chargeStatus_ =   GROUP_DISCHARGE;
      cycle = groupParam_.dc_cycle;
    }
  }else{
    chargeStatus_ =  ChargeStatus::GROUP_R_TEST;
  }
  }
  // static int last_time = 0;
  auto curTime = UtilTime::GetSystemTimeCount();

  if (curTime - collectTime_ >= cycle || collectTime_ > curTime) {  //修改时间后，且时间是往前修改，立即更新采集时间
    CalAverage(true);
    collectTime_ = curTime;
  }

  int groupRCycle = groupParam_.r_cycle * 86400;
  if (groupParam_.r_next_time > 0) {  //开启内阻定期采集
    //修改时间后，且时间是往前修改,导致上次采集时间大于当前时间，重置内阻采集时间
    if (groupParam_.r_last_time > curTime) {
      groupParam_.r_last_time = 0;
      groupParam_.r_next_time =
          UtilTime::GetTodayMorningCount() + groupRCycle + groupParam_.r_time;
      auto& config = ConfigGroup::GetInstance();
      config.SetGroupParam(groupIndex_, groupParam_);
      config.FileChange();
      config.Save();
      collectRStatus_ = 0;
    }

    //更新下一次采集时间
    if (curTime > groupParam_.r_next_time) {
      if (groupParam_.r_last_time == 0) {
        groupParam_.r_last_time = -1;
      }
      groupParam_.r_next_time = groupParam_.r_next_time + groupRCycle;
      auto& config = ConfigGroup::GetInstance();
      config.SetGroupParam(groupIndex_, groupParam_);
      config.FileChange();
      config.Save();
    }

    // MeasureAllR中如果不满足条件可以执行内阻测试，将不会修改r_last_time，线程继续尝试，直至满足条件进行自动内阻测试
    //下一次采集时间和上一次采集时间差值大于一个周期，满足条件启动内阻自动测试
    if (groupParam_.r_last_time > 0 && groupParam_.r_next_time - groupParam_.r_last_time > groupRCycle) {
      if (groupParam_.r_next_time - curTime < groupRCycle) {
        string errMsg;
        MeasureAllR(2, errMsg);
        SPDLOG_DEBUG("MeasureAllR {0}", errMsg.c_str());
      }
    }

    if (groupParam_.r_last_time < 0) {  //没有上一次采集时间，但已经过了周期。满足条件启动内阻自动测试
      string errMsg;
      MeasureAllR(2, errMsg);
      SPDLOG_DEBUG("MeasureAllR {0}", errMsg.c_str());
    }
  }
  int depth = nullptr == soc_ ? remainVolume_ : 100 - remainVolume_;

  if(true == mgr.hasHalfDischarge(groupIndex_) && lastDepth_ != depth) {
    lastDepth_ = depth;
      mgr.dischargeUpdate(groupIndex_, 0, depth);
  }
//dischargeStatus
  if(chargeStatus_ != chargeStatusLast_){
    SPDLOG_INFO("group status change group:{0} from:{1} to:{2} i:{3} remainVolume:{4}",
                groupIndex_, static_cast<int>(chargeStatusLast_),
                static_cast<int>(chargeStatus_), groupIValue_, remainVolume_);
    if(GROUP_DISCHARGE == chargeStatus_){
        // charge_changed = true;
        mgr.dischargeStart(groupIndex_, depth);
        SPDLOG_INFO("discharge start reset counters group:{0} lastStatus:{1} remainVolume:{2}",
                    groupIndex_, static_cast<int>(chargeStatusLast_), remainVolume_);
        // New discharge session must not inherit Ah/time counters from a previous discharge.
        dischargeVolume_ = 0;
        dischargeTime_ = 0;
        chargeUpdateTime_ = 0;

        // 记录放电开始时各节电池电压/SOC，供 SOH 和剩余容量估算使用
        batVFullAtDischargeStart_.clear();
        batRemainVolumeAtDischargeStart_.clear();
        for (const auto& bat : batterys_) {
          if (bat != nullptr && bat->vValue_ > ERROR_DATA_VALUE + 1) {
            batVFullAtDischargeStart_.push_back(bat->vValue_);
          } else {
            batVFullAtDischargeStart_.push_back(0);
          }
          if (remainVolume_ >= 0) {
            batRemainVolumeAtDischargeStart_.push_back(remainVolume_);
          } else if (bat != nullptr && bat->remainVolume_ >= 0) {
            batRemainVolumeAtDischargeStart_.push_back(bat->remainVolume_);
          } else {
            batRemainVolumeAtDischargeStart_.push_back(100);
          }
        }
      //discharge start
    }else{
        if (chargeStatusLast_ == GROUP_DISCHARGE) {
          SPDLOG_INFO("update bat soh after discharge group:{0}", groupIndex_);
          UpdateBatSohAfterDischarge();
          batSohPrimedOnce_ = true;
        }
        mgr.dischargeUpdate(groupIndex_, UtilTime::GetSystemTimeCount(), depth);
        lastDepth_ = -1;
      //discharge end
    }
    chargeStatusLast_ = chargeStatus_;
  }
//DischargeRecord
  return true;
}


void Group::CheckAlarmByThreshold() {
  auto& aMng = AlarmManager::GetInstance();

  // 校验阀值参数,阈值参数在有效范围内才进行检查是否告警和恢复
  if (groupThreshold_.max_vol_isValid()) {
      if (groupVValue_ > groupThreshold_.max_vol) {  //组电压过高报警
          auto alarm = make_shared<AlarmInfo>(-1, 0, groupIndex_, 0, ALARM_V_GROUP_TOO_LARGE, groupVValue_);
          aMng.AddAlarm(alarm);
          alarmStatus_[4] = 1;
      } else if (groupVValue_ < groupThreshold_.max_vol - 0.1) {  //恢复(告警阀值回差)
          aMng.ResAlarm(groupIndex_, ALARM_V_GROUP_TOO_LARGE);
          alarmStatus_[4] = 0;
      }
  } else {
      aMng.ResAlarm(groupIndex_, ALARM_V_GROUP_TOO_LARGE);
      alarmStatus_[4] = 0;
  }

  //组电压过低报警
  if (groupThreshold_.min_vol_isValid()) {
      if (groupVValue_ < groupThreshold_.min_vol && groupVValue_ > ERROR_DATA_VALUE + 1) {  //组电压过低告警
          auto alarm = make_shared<AlarmInfo>(-1, 0, groupIndex_, 0, ALARM_V_GROUP_TOO_SMALL, groupVValue_);
          aMng.AddAlarm(alarm);
          alarmStatus_[5] = 1;
      } else if (groupVValue_ > groupThreshold_.min_vol + 0.1) {  //恢复
          aMng.ResAlarm(groupIndex_, ALARM_V_GROUP_TOO_SMALL);
          alarmStatus_[5] = 0;
      }
  } else {
      aMng.ResAlarm(groupIndex_, ALARM_V_GROUP_TOO_SMALL);
      alarmStatus_[5] = 0;
  }

  if (groupThreshold_.max_c_cur_isValid() && groupIValue_ > groupThreshold_.max_c_cur) {  //充电电流过高告警
      auto alarm = make_shared<AlarmInfo>(-1, 0, groupIndex_, 0, ALARM_I_CHARGE_TOO_LARGE, groupIValue_);
      aMng.AddAlarm(alarm);
      alarmStatus_[0] = 1;
  } else {  //恢复
      aMng.ResAlarm(groupIndex_, ALARM_I_CHARGE_TOO_LARGE);
      alarmStatus_[0] = 0;
  }
  if (groupThreshold_.max_dc_cur_isValid() && groupIValue_ < 0 && groupIValue_ > ERROR_DATA_VALUE &&
      fabs(groupIValue_) > groupThreshold_.max_dc_cur) {  //放电电流过高
      auto alarm = make_shared<AlarmInfo>(-1, 0, groupIndex_, 0, ALARM_I_DISCHARGE_TOO_LARGE, groupIValue_);
      aMng.AddAlarm(alarm);
      alarmStatus_[1] = 1;
  } else {  //恢复
      aMng.ResAlarm(groupIndex_, ALARM_I_DISCHARGE_TOO_LARGE);
      alarmStatus_[1] = 0;
  }

  bool volEquAlarm = false;
  bool rEquAlarm = false;
  for (auto bat : batterys_) {
    float fv = bat->vValue_;
    float ft = bat->tValue_;
    float fr = bat->rValue_;

    int port = bat->port_;
    int addr = bat->addr_;
    if (fv <= INIT_DATA_VALUE + 0.1 && ft < +INIT_DATA_VALUE + 0.1) {
      continue;  //未采集，不计算
    }
    if (fv <= ERROR_DATA_VALUE + 0.1 && ft <= ERROR_DATA_VALUE + 0.1) {  //通讯告警
      auto alarm =
          make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_BAT_COMMUNICATION_EXCEPTION, 0);
      aMng.AddAlarm(alarm);
      continue;
    } else {
      aMng.ResAlarm(port, addr, ALARM_BAT_COMMUNICATION_EXCEPTION);
    }

    if (chargeStatus_ == GROUP_CHARGE) {     //充电
      if (groupThreshold_.max_c_vol_isValid() && fv > groupThreshold_.max_c_vol) {  //充电电压过大
        auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_V_CHARGE_TOO_LARGE, fv);
        aMng.AddAlarm(alarm);
        bat->SetAlarm(ALARM_V_CHARGE_TOO_LARGE, true);
      } else {
        aMng.ResAlarm(port, addr, ALARM_V_CHARGE_TOO_LARGE);
        bat->SetAlarm(ALARM_V_CHARGE_TOO_LARGE, false);
      }
    } else if (chargeStatus_ == GROUP_DISCHARGE) {      //放电
      if (groupThreshold_.min_dc_vol_isValid() && fv > 0 && fv < groupThreshold_.min_dc_vol) {  //放电电压过小
        auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_V_DISCHARGE_TOO_SMALL, fv);
        aMng.AddAlarm(alarm);
        bat->SetAlarm(ALARM_V_DISCHARGE_TOO_SMALL, true);
      } else {
        aMng.ResAlarm(port, addr, ALARM_V_DISCHARGE_TOO_SMALL);
        bat->SetAlarm(ALARM_V_DISCHARGE_TOO_SMALL, false);
      }
    } else {                                  //浮充
      if (groupThreshold_.max_fc_vol_isValid() && fv > groupThreshold_.max_fc_vol) {  //浮充电压上限
        auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_V_FC_TOO_LARGE, fv);
        aMng.AddAlarm(alarm);
        bat->SetAlarm(ALARM_V_FC_TOO_LARGE, true);
      } else {
        aMng.ResAlarm(port, addr, ALARM_V_FC_TOO_LARGE);
        bat->SetAlarm(ALARM_V_FC_TOO_LARGE, false);
        aMng.ResAlarm(port, addr, ALARM_V_CHARGE_TOO_LARGE);
        bat->SetAlarm(ALARM_V_CHARGE_TOO_LARGE, false);
      }

      if (groupThreshold_.min_fc_vol_isValid() && fv < groupThreshold_.min_fc_vol && fv > ERROR_DATA_VALUE) {  //浮充电压下限
        auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_V_FC_TOO_SMALL, fv);
        aMng.AddAlarm(alarm);
        bat->SetAlarm(ALARM_V_FC_TOO_SMALL, true);
      } else {
        aMng.ResAlarm(port, addr, ALARM_V_FC_TOO_SMALL);
        bat->SetAlarm(ALARM_V_FC_TOO_SMALL, false);
        aMng.ResAlarm(port, addr, ALARM_V_DISCHARGE_TOO_SMALL);
        bat->SetAlarm(ALARM_V_DISCHARGE_TOO_SMALL, false);
      }
    }

    // 设置有温度阈值，才进行检查是否告警和恢复
    if (fabs(groupThreshold_.max_temp - groupThreshold_.min_temp) > 0.01) { //旧版本两个默认值都是0，此时是没设置告警的
        if (groupThreshold_.max_temp_isValid()) {
            //检查温度告警
            if (ft > groupThreshold_.max_temp) {  //温度上限
                auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_T_BATTERY_TOO_LARGE, ft);
                aMng.AddAlarm(alarm);
                bat->SetAlarm(ALARM_T_BATTERY_TOO_LARGE, true);
            } else {
                aMng.ResAlarm(port, addr, ALARM_T_BATTERY_TOO_LARGE);
                bat->SetAlarm(ALARM_T_BATTERY_TOO_LARGE, false);
            }
        } else {
            aMng.ResAlarm(port, addr, ALARM_T_BATTERY_TOO_LARGE);
            bat->SetAlarm(ALARM_T_BATTERY_TOO_LARGE, false);
        }

        if (groupThreshold_.min_temp_isValid()) {
            if (ft < groupThreshold_.min_temp && ft > ERROR_DATA_VALUE) {  //温度下限
                auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_T_BATTERY_TOO_SMALL, ft);
                aMng.AddAlarm(alarm);
                bat->SetAlarm(ALARM_T_BATTERY_TOO_SMALL, true);
            } else {
                aMng.ResAlarm(port, addr, ALARM_T_BATTERY_TOO_SMALL);
                bat->SetAlarm(ALARM_T_BATTERY_TOO_SMALL, false);
            }
        } else {
            aMng.ResAlarm(port, addr, ALARM_T_BATTERY_TOO_SMALL);
            bat->SetAlarm(ALARM_T_BATTERY_TOO_SMALL, false);
        }
    } else {
        aMng.ResAlarm(port, addr, ALARM_T_BATTERY_TOO_LARGE);
        bat->SetAlarm(ALARM_T_BATTERY_TOO_LARGE, false);
        aMng.ResAlarm(port, addr, ALARM_T_BATTERY_TOO_SMALL);
        bat->SetAlarm(ALARM_T_BATTERY_TOO_SMALL, false);
    }

    float vEquilibrium = bat->vEquilibrium_;
    float rEquilibrium = bat->rEquilibrium_;
    float rRate = bat->rRate_;
    if (fr > ERROR_DATA_VALUE + 0.1 && groupThreshold_.max_rc_ir_isValid()) {  //内阻小于0的时候意味着采集内阻值失败，不做检查
      //检查电阻变化率告警
      if (rRate > groupThreshold_.max_rc_ir) {
        auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_R_CHANGE_TOO_LARGE, rRate);
        aMng.AddAlarm(alarm);
        bat->SetAlarm(ALARM_R_CHANGE_TOO_LARGE, true);
      } else {
        aMng.ResAlarm(port, addr, ALARM_R_CHANGE_TOO_LARGE);
        bat->SetAlarm(ALARM_R_CHANGE_TOO_LARGE, false);
      }

      //电阻均衡度
      if (groupThreshold_.max_equ_ir_isValid() && fabs(rEquilibrium) > groupThreshold_.max_equ_ir && rEquilibrium > ERROR_DATA_VALUE) {
        auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_R_EQUILIBRIUM_TOO_LARGE,
                                            rEquilibrium);
        aMng.AddAlarm(alarm);
        rEquAlarm = true;
        bat->SetAlarm(ALARM_R_EQUILIBRIUM_TOO_LARGE, true);
      } else {
        aMng.ResAlarm(port, addr, ALARM_R_EQUILIBRIUM_TOO_LARGE);
        bat->SetAlarm(ALARM_R_EQUILIBRIUM_TOO_LARGE, false);
      }
    }

    //检查电压均衡度告警
    if (groupThreshold_.max_equ_vol_isValid() &&
    fabs(vEquilibrium) > groupThreshold_.max_equ_vol && vEquilibrium > ERROR_DATA_VALUE) {
      auto alarm =
          make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_V_EQUILIBRIUM_TOO_LARGE, vEquilibrium);
      aMng.AddAlarm(alarm);
      volEquAlarm = true;
      bat->SetAlarm(ALARM_V_EQUILIBRIUM_TOO_LARGE, true);
    } else {
      aMng.ResAlarm(port, addr, ALARM_V_EQUILIBRIUM_TOO_LARGE);
      bat->SetAlarm(ALARM_V_EQUILIBRIUM_TOO_LARGE, false);
    }

    //温度变化率超限告警
    float tRate = bat->tRate_;
    if (groupThreshold_.max_t_change_isValid() &&
    fabs(tRate) > groupThreshold_.max_t_change && tRate > ERROR_DATA_VALUE) {
      auto alarm = make_shared<AlarmInfo>(port, addr, groupIndex_, bat->batIndex_, ALARM_T_CHARGE_TOO_LARGE, tRate);
      aMng.AddAlarm(alarm);
      bat->SetAlarm(ALARM_T_CHARGE_TOO_LARGE, true);
    } else {
      aMng.ResAlarm(port, addr, ALARM_T_CHARGE_TOO_LARGE);
      bat->SetAlarm(ALARM_T_CHARGE_TOO_LARGE, false);
    }
  }

  alarmStatus_[2] = volEquAlarm ? 1 : 0;
  alarmStatus_[3] = rEquAlarm ? 1 : 0;
}

void Group::AverageCalLoop() {
  RunThreadNum_++;
  defer _(nullptr, std::bind([&] { RunThreadNum_--; }));

  std::this_thread::sleep_for(1000ms);
  while (groupRun_) {
    if (sleepStatus_ == SensorSleepStatus::SENSOR_SLEEP) {
      std::this_thread::sleep_for(1000ms);
      continue;
    }
    //        long ts = UtilTime::GetMillisecond();
    std::this_thread::sleep_for(200ms);
//    std::unique_lock<mutex> lk(mtxGroupConfig_);  //避免设置参数时，与当前线程计算相冲突
    CalGroupI();
    CalNextMesTime();
    CalGroupV();
    CalAverage(false);
    CheckAlarmByThreshold();
    CollectLimit();
    Invalidate(0);
    RefreshShm();
    //        long te = UtilTime::GetMillisecond();
    //        cout<<"ustime:"<<te - ts<<endl;
  }
}

void Group::HistoryLoop() {
  RunThreadNum_++;
  defer _(nullptr, std::bind([&] { RunThreadNum_--; }));

  long curTime = 0;
  int timeCount = 0;
  int updateTime = 0;

  int tCount = 10;
  while (tCount-- > 0) {  //等待5s,尽量模块采集完一轮数据，然后再做数据存储和相关计算
    if (!groupRun_) break;
    this_thread::sleep_for(500ms);
  }
  auto &sys_cfg = ConfigSystem::GetInstance();
  auto [hisStatus, PeriodTime, DCPeriodTime] = sys_cfg.GetHistoryInfo();
  auto& hisMng = HistoryDataManager::GetInstance();

  GetBatAllVolumeAndTime();
  UpdateRemainVolume();

  ChargeStatus lastStatus = GROUP_FULLCHARGE;
  while (groupRun_) {
    if(true == sys_cfg.GetHistoryFlag()){
      sys_cfg.SetHistoryFlag(false);
      auto [aa, bb, cc] = sys_cfg.GetHistoryInfo();
      hisStatus = aa;
      PeriodTime = bb;
      DCPeriodTime = cc;
      SPDLOG_DEBUG("storage_test tm_ch:{0}  tm_dis:{1}",PeriodTime, DCPeriodTime);
    }
    timeCount = PeriodTime;  //默认15min存储一次数据
    curTime = UtilTime::GetSystemTimeCount();
    if (chargeStatus_ == GROUP_DISCHARGE) {
      timeCount = DCPeriodTime;  //充放电情况下10s存储一次

      if (lastStatus != GROUP_DISCHARGE) {  //非放电转放电状态，计算一次容量和时间
        lastStatus = GROUP_DISCHARGE;
        GetBatAllVolumeAndTime();
      }

    } else {
      if (curTime - updateTime > 20) {  //非放电状态更新
        UpdateRemainVolume();
        updateTime = curTime;
      }
    }

    if(0 == timeCount){
      timeCount = 5;    //后续需要给5Si一个语句
    }

    if (curTime % timeCount != 0) {
      this_thread::sleep_for(500ms);
      continue;
    }

    if (chargeStatus_ == GROUP_DISCHARGE) {
      dischargeTime_ += timeCount;
      dischargeVolume_ += timeCount * fabs(groupIValue_);
    }

    UpdateRemainVolume();

    if (hisStatus == 0) {
      this_thread::sleep_for(100ms);
      continue;
    }

    auto du = make_shared<InstDataUnit>();
    du->group_ = groupIndex_;
    du->time_ = curTime;
    du->data_.push_back(groupVValue_);  //组电压
    du->data_.push_back(groupIValue_);  //组电流

    for (auto bat : batterys_) {
      if (!groupRun_) {
        SPDLOG_ERROR("HistoryDataThreadProcess threadStop. group {0}", groupIndex_);
        return;
      }
      du->data_.push_back(bat->vValue_);  //电压
      du->data_.push_back(bat->tValue_);  //温度
      du->data_.push_back(bat->rValue_);  //内阻
    }

    hisMng.InsertData(du);

    this_thread::sleep_for(1100ms);
  }
  SPDLOG_ERROR("HistoryDataThreadProcess threadStop, group {0}", groupIndex_);
}

tuple<int, int, int> Group::GetCollectionParam() {
    if (sleepStatus_ == SensorSleepStatus::SENSOR_AWAKEN) {
        return {collectTime_, groupParam_.try_cnt + 1, groupParam_.r_last_time};
    }
    return {0, 0, 0};//休眠状态，不进行采集
}

//计算所有蓄电池总放电容量及总放电时间
void Group::GetBatAllVolumeAndTime() {
  if (soc_ == nullptr) {
    return;
  }
  //放电时获取负载电流，没有电流或非放电状态则用填写的负载电流
  float load_i;
  if (groupIValue_ > ERROR_DATA_VALUE && chargeStatus_ == GROUP_DISCHARGE) {
    load_i = fabs(groupIValue_);
  } else {
    load_i = groupInfo_.load_cur;
  }

  if (load_i < 0) {
    return;
  }

  int iRemainTime = 0;
  for (auto bat : batterys_) {
    if(nullptr == bat) {
      continue;
    }
    if (bat->allDischargeTime_ <= 0) {  //没有完全放电记录，使用导入数据进行计算
      bat->allDischargeTime_ = soc_->GetDischargeTime();
    }

    float fT = bat->tValue_;
    if (fT <= ERROR_DATA_VALUE + 1) {
      auto sensor = bat->GetSensor();
      if(nullptr != sensor) {
        sensor->MeasureT(true);  //手动采集温度
        fT = sensor->GetValueT();
      }else{
        SPDLOG_ERROR("sensor of bat port:{0} addr:{1} is null, check xbus.toml and group.toml", bat->GetPort(), bat->GetAddr());
      }
      if (fT <= ERROR_DATA_VALUE + 1) fT = 25;// 使用默认温度25进行计算
    }

    // float fVol = soc_->CountAllVol(groupInfo_.std_cap, load_i, fT);
    float fVol = soc_->CountAllVolV1(groupInfo_.std_cap, load_i, fT);
    if (bat->allDischargeVolume_ <= 0.00001) {
      bat->allDischargeVolume_ = fVol;
    }
    if (bat->allDischargeTime_ <= 0) {  //即没放电记录，也没输入放电时间
      bat->allDischargeTime_ = (bat->allDischargeVolume_ / load_i) * 60 * 0.95f;
    }

    if (iRemainTime <= 0 || (iRemainTime > bat->allDischargeTime_ && bat->allDischargeTime_ >= 0)) {
      iRemainTime = bat->allDischargeTime_;
    }

    // SOH 在放电结束(GROUP_DISCHARGE->其它状态)时由 UpdateBatSohAfterDischarge() 统一计算一次
  }

  remainTime_ = iRemainTime > 0 ? iRemainTime : ERROR_DATA_VALUE;

  dischargeVolume_ = 0;
  dischargeTime_ = 0;
  //上次放电为非完全放电，则计算放电容量并加上标准放电记录的剩余电压差部分放电容量（未实现）

  // 从未发生 GROUP_DISCHARGE 结束时，至少算一次 SOH，避免 bat->soh_ 一直为 INIT_DATA_VALUE
  if (!batSohPrimedOnce_ && chargeStatus_ != GROUP_DISCHARGE) {
    UpdateBatSohAfterDischarge();
    batSohPrimedOnce_ = true;
  }
}

// 放电结束或首次初始化：SOH = 估算实际全放容量(Ah) / 当前工况额定 fVol × 100
// 1) 电压曾到截止：分子 = allDischargeVolume_（满放实测 Ah）
// 2) 未到截止但有放电积分：分子 = dischargedSessionAh + EstimateRemainVol（按单体电压用 SOC 表估算剩余）
void Group::UpdateBatSohAfterDischarge() {
  if (soc_ == nullptr) {
    return;
  }
  float load_i = groupInfo_.load_cur;
  if (load_i <= 0) {
    return;
  }

  const int vParam = groupInfo_.std_vol / 2;
  const float stopV = soc_->GetStopV(load_i) * static_cast<float>(vParam);
  const float dischargedSessionAh = static_cast<float>(dischargeVolume_) / 3600.0f;

  for (size_t bi = 0; bi < batterys_.size(); ++bi) {
    auto bat = batterys_[bi];
    if (nullptr == bat) {
      continue;
    }

    float fT = bat->tValue_;
    if (fT <= ERROR_DATA_VALUE + 1) {
      auto sensor = bat->GetSensor();
      if (sensor != nullptr) {
        sensor->MeasureT(true);
        fT = sensor->GetValueT();
      }
      if (fT <= ERROR_DATA_VALUE + 1) {
        fT = 25.0f;
      }
    }

    float fVol = soc_->CountAllVolV1(groupInfo_.std_cap, load_i, fT);
    const float measuredAhConfig = bat->allDischargeVolume_;

    const bool vValid = bat->vValue_ > 0 && bat->vValue_ > ERROR_DATA_VALUE + 1;
    const bool reachedStopV =
        vValid && bat->vValue_ <= stopV && fabs(stopV - bat->vValue_) < 0.2f;

    float numeratorAh = 0.0f;

    if (reachedStopV && measuredAhConfig > 0.00001f) {
      // 满放到截止电压：直接使用实测全放容量
      numeratorAh = measuredAhConfig;
      SPDLOG_INFO(
          "soh (stopV) group:{0} bat:{1} numeratorAh:{2} fVol:{3}",
          groupIndex_, bat->batIndex_, numeratorAh, fVol);
    } else if (vValid && dischargedSessionAh > 0.00001f) {
      // 未到截止但有放电积分：用 SOC 表按当前单体电压估算剩余可放 Ah
      const float vPerCell = bat->vValue_ / static_cast<float>(vParam);
      // 放电开始时的单体满电压
      float vFullPerCell = 0;
      if (bi < batVFullAtDischargeStart_.size() && batVFullAtDischargeStart_[bi] > 0) {
        vFullPerCell = batVFullAtDischargeStart_[bi] / static_cast<float>(vParam);
      }
      const float estimateRemainAh =
          soc_->EstimateRemainVol(groupInfo_.std_cap, load_i, fT, vPerCell, vFullPerCell);
      numeratorAh = dischargedSessionAh + estimateRemainAh;
      SPDLOG_INFO(
          "soh (partial,soc) group:{0} bat:{1} dischargedAh:{2} estimateRemainAh:{3} "
          "numeratorAh:{4} fVol:{5} vPerCell:{6} vFullPerCell:{7}",
          groupIndex_, bat->batIndex_, dischargedSessionAh, estimateRemainAh,
          numeratorAh, fVol, vPerCell, vFullPerCell);
    } else if (measuredAhConfig > 0.00001f) {
      // 无放电积分但配置有历史全放容量
      numeratorAh = measuredAhConfig;
      SPDLOG_INFO(
          "soh (config) group:{0} bat:{1} numeratorAh:{2} fVol:{3}",
          groupIndex_, bat->batIndex_, numeratorAh, fVol);
    }

    if (fVol > 0.00001f && numeratorAh > 0.00001f) {
      float ratio = 100.0f * numeratorAh / fVol;
      bat->soh_ = static_cast<int>(ratio + 0.5f);
      if (bat->soh_ > 100) {
        bat->soh_ = 100;
      }
      if (bat->soh_ < 0) {
        bat->soh_ = 0;
      }
    } else {
      bat->soh_ = 100;
    }
  }
}

float Group::GetCapVol(float i_load, float temp){
  if (soc_ == nullptr) {
    return 0;
  }

  SPDLOG_DEBUG(" ++++++  before get all volume std_cap:{0}, i_load:{1}, temp:{2}", groupInfo_.std_cap,i_load,temp);
  return soc_->CountAllVolV1(groupInfo_.std_cap, i_load, temp);
}

static float i_load_legal = ERROR_DATA_VALUE;
float Group::GetGroupILoad(){
  if(groupILoad_ > ERROR_DATA_VALUE){
    i_load_legal = groupILoad_;
  }
  return i_load_legal;
}

//更新剩余电量和剩余时间
void Group::UpdateRemainVolume() {
  if (soc_ == nullptr) {
    remainVolume_ = Xbat::Capacity::FLOAT_MIN;
    remainTime_ = Xbat::Capacity::FLOAT_MIN;
    return;
  }
  auto& config = ConfigGroup::GetInstance();

  //计算截止电压系数，每节电池由多节2V小电池组成
  int vParam = groupInfo_.std_vol / 2;
  //获取负载电流，没有电流则用填写的负载电流
  float load_i;
  if (groupIValue_ != ERROR_DATA_VALUE && chargeStatus_ == GROUP_DISCHARGE) {
    load_i = fabs(groupIValue_);
  } else {
    load_i = groupInfo_.load_cur;
  }
  float stopV = soc_->GetStopV(load_i) * vParam;
  // SPDLOG_INFO("update remain volume group:{0} stopV:{1}", groupIndex_, stopV);

  uint32_t chargeAddVolume = 0;
  if (chargeStatus_ == GROUP_CHARGE && groupIValue_ > ERROR_DATA_VALUE + 1) {
    long now = UtilTime::GetSystemTimeCount();
    if (chargeUpdateTime_ > 0 && now >= chargeUpdateTime_) {
      chargeAddVolume = static_cast<uint32_t>((now - chargeUpdateTime_) * groupIValue_);
    }
    chargeUpdateTime_ = now;
  } else {
    chargeUpdateTime_ = 0;
  }

  int iRemainTime = -1;
  int iRemainVolume = -1;
  int batIndexForRemain = 0;
  for (auto bat : batterys_) {
    switch (chargeStatus_) {
      case GROUP_DISCHARGE: {
        //计算电池剩余放电时间（总可放电时间-当前已放电时间）min
        int remainTime = (bat->allDischargeTime_ * 60 - dischargeTime_) / 60;
        bat->remainTime_ = remainTime > 0 ? remainTime : 0;

        //电池模块已经放电达到截止电压，将放电时间和放电容量保存到数据库，存为下一次的总放电时间和总放电容量
        if (bat->vValue_ > 0 && bat->vValue_ <= stopV && fabs(stopV - bat->vValue_) < 0.2) {
          bat->allDischargeVolume_ = dischargeVolume_ / 3600;
          bat->allDischargeTime_ = dischargeTime_ / 60;
          SPDLOG_INFO("update all discharge volume and time group:{0} bat:{1} volume:{2} time:{3}", groupIndex_, bat->batIndex_, bat->allDischargeVolume_, bat->allDischargeTime_);
          config.SetRSensorDischargeInfo(groupIndex_, bat->batIndex_ - 1, dischargeVolume_ / 3600, dischargeTime_ / 60);
          config.FileChange();
        }

        //更新当前剩余放电容量：从放电开始时的SOC扣减，避免FULLCHARGE(99%)切到放电时直接从100%重算。
        if (bat->allDischargeVolume_ <= 0.00001f) {
          bat->remainVolume_ = (bat->remainVolume_ >= 0) ? bat->remainVolume_ : 100;
        } else if (bat->vValue_ > 0 && bat->vValue_ <= stopV) {
          bat->remainVolume_ = 0;
        } else {
          float startVolume = 100.0f;
          if (batIndexForRemain < batRemainVolumeAtDischargeStart_.size() &&
              batRemainVolumeAtDischargeStart_[batIndexForRemain] >= 0) {
            startVolume = batRemainVolumeAtDischargeStart_[batIndexForRemain];
          } else if (bat->remainVolume_ >= 0) {
            startVolume = bat->remainVolume_;
          } else if (remainVolume_ >= 0) {
            startVolume = remainVolume_;
          }

          float maxDischargeVolume = bat->allDischargeVolume_ * 3600.0f;
          float dischargePercent = maxDischargeVolume > 0.00001f
                                       ? 100.0f * dischargeVolume_ / maxDischargeVolume
                                       : 0.0f;
          float batRV = startVolume - dischargePercent;
          if (batRV < 0.0f) {
            batRV = 0.0f;
          }
          bat->remainVolume_ = batRV > 99.0f ? 99.0f : batRV;
        }

        if (iRemainVolume < 0 || iRemainVolume > bat->remainVolume_) {
          iRemainVolume = bat->remainVolume_;
        }

        // if (bat->remainTime_ == 0) {
        //   if (bat->remainVolume_ == 0) {  //剩余容量和剩余时间同时为0，才将组剩余时间置为0
        //     iRemainTime = 0;
        //   }
        // } else if (iRemainTime < 0 || iRemainTime > bat->remainTime_) {
        //   iRemainTime = bat->remainTime_;
        // }
        if (iRemainTime < 0 || iRemainTime > bat->remainTime_) {
          iRemainTime = bat->remainTime_;
        }

        break;
      }
      case GROUP_CHARGE:
        if (groupIValue_ > ERROR_DATA_VALUE + 1 && bat->allDischargeVolume_ > 0.00001) {
          float currentVolume = bat->remainVolume_ >= 0 ? bat->remainVolume_ : remainVolume_;
          if (currentVolume < 0) {
            currentVolume = 0;
          }
          float maxChargeVolume = bat->allDischargeVolume_ * 3600;
          uint32_t batChargeAddVolume = chargeAddVolume;
          if (maxChargeVolume > 0 && batChargeAddVolume > maxChargeVolume) {
            batChargeAddVolume = maxChargeVolume;
          }
          float batRV = currentVolume + 100.0f * batChargeAddVolume / maxChargeVolume;
          bat->remainVolume_ = batRV > 99.0f ? 99.0f : batRV;
          if (bat->allDischargeTime_ > 0) {
            bat->remainTime_ = bat->allDischargeTime_ * bat->remainVolume_ / 100;
          }
          if (iRemainVolume < 0 || iRemainVolume > bat->remainVolume_) {
            iRemainVolume = bat->remainVolume_;
          }
          if (bat->remainTime_ >= 0 && (iRemainTime < 0 || iRemainTime > bat->remainTime_)) {
            iRemainTime = bat->remainTime_;
          }
        } else if (bat->remainVolume_ >= 0) {
          if (iRemainVolume < 0 || iRemainVolume > bat->remainVolume_) {
            iRemainVolume = bat->remainVolume_;
          }
          if (bat->remainTime_ >= 0 && (iRemainTime < 0 || iRemainTime > bat->remainTime_)) {
            iRemainTime = bat->remainTime_;
          }
        }
        break;
      case GROUP_FULLCHARGE:
        if (groupIValue_ > ERROR_DATA_VALUE + 1) {
          bat->remainVolume_ = 99;
          if (bat->allDischargeTime_ > 0) {
            bat->remainTime_ = bat->allDischargeTime_ * bat->remainVolume_ / 100;
          }
          if (iRemainVolume < 0 || iRemainVolume > bat->remainVolume_) {
            iRemainVolume = bat->remainVolume_;
          }
          if (bat->remainTime_ >= 0 && (iRemainTime < 0 || iRemainTime > bat->remainTime_)) {
            iRemainTime = bat->remainTime_;
          }
        } else {
          bat->remainVolume_ = ERROR_DATA_VALUE;
        }
        break;
    }
    ++batIndexForRemain;
  }

  config.Save();

  if (chargeStatus_ == GROUP_DISCHARGE) {
    static long lastDebugTime = 0;
    long now = UtilTime::GetSystemTimeCount();
    int debugInterval = ConfigGlobal::GetInstance().GetDebugLogInterval();
    if (now - lastDebugTime >= debugInterval) {
      lastDebugTime = now;
      SPDLOG_DEBUG("updaterv group:{0} rTime:{1} rVolume:{2} disTime:{3} disVolume:{4} stopV:{5}",
                   groupIndex_, iRemainTime, iRemainVolume, dischargeTime_, dischargeVolume_, stopV);
    }
  }

  if (iRemainVolume >= 0) {
    remainVolume_ = iRemainVolume;
  }
  if (iRemainTime >= 0) {
    remainTime_ = iRemainTime;
  }

  if (chargeStatus_ == GROUP_DISCHARGE) {
    if (remainVolume_ < 0) {
      remainTime_ = Xbat::Capacity::FLOAT_MIN;
    }else if(0 == remainVolume_){
      remainTime_ = 0;
    }
  } else if (chargeStatus_ != GROUP_CHARGE && chargeStatus_ != GROUP_FULLCHARGE) {
    remainTime_ = Xbat::Capacity::FLOAT_MIN;
  }
}

void Group::CollectLimit(){
  float v_min = Xbat::Capacity::FLOAT_MAX;
  float t_max = Xbat::Capacity::FLOAT_MIN;
  float v_max = Xbat::Capacity::FLOAT_MIN;
  float t_min = Xbat::Capacity::FLOAT_MAX;
  float r_rate_max = Xbat::Capacity::FLOAT_MIN;
  float r_max = Xbat::Capacity::FLOAT_MIN;
  float r_min = Xbat::Capacity::FLOAT_MAX;

  int v_max_index = -9999;
  int v_min_index = -9999;
  int t_max_index = -9999;
  int t_min_index = -9999;
  int r_max_index = -9999;
  int r_min_index = -9999;

  float v_total = 0.0f;
  float t_total = 0.0f;
  int count = 0;

  for (size_t idx = 0; idx < batterys_.size(); ++idx) {
    auto& bat = batterys_[idx];
    if (bat) {
      auto[v, t, r, lastMeasureTime_, lastMeasureRTime_, rUpdate, tRate_] = bat->GetLegalMeasureData();
      if(v <= ERROR_DATA_VALUE || t <= ERROR_DATA_VALUE ){
        continue;
      }
//      <float, float, float, float>
      //todo
      //电压均衡度,内阻基准之,内阻变化率.内阻均衡度,后续判断.
      auto [vEquilibrium_, fRBase_, rRate_, rEquilibrium_] =  bat->GetCalcData();
      int batIndex = static_cast<int>(idx) + 1;
      if(v_min > v){
        v_min = v;
        v_min_index = batIndex;
      }
      if(v_max < v){
        v_max = v;
        v_max_index = batIndex;
      }
      if(t_max < t){
        t_max = t;
        t_max_index = batIndex;
      }
      if(r_max < r){
        r_max = r;
        r_max_index = batIndex;
      }
      if(r_min > r){
        r_min = r;
        r_min_index = batIndex;
      }
      if(t_min > t){
        t_min = t;
        t_min_index = batIndex;
      }
      v_total += v;
      t_total += t;
      count +=1;
      if(r_rate_max < rRate_){
        r_rate_max = rRate_;
      }
    }
  }
  groupLimit_.v_min = v_min;
  groupLimit_.v_max = v_max;
  groupLimit_.t_min = t_min;
  groupLimit_.t_max = t_max;
  if (count > 0) {
    groupLimit_.t_level = t_total / count;
    groupLimit_.v_level = v_total / count;
    float avg = groupLimit_.v_level;
    float highDiff = v_max - avg;
    float lowDiff = avg - v_min;
    float avgDiff = highDiff > lowDiff ? highDiff : lowDiff;
    groupLimit_.v_avg_diff_mv = static_cast<int>(avgDiff * 1000.0f + 0.5f);
    groupLimit_.v_range_mv = static_cast<int>((v_max - v_min) * 1000.0f + 0.5f);
  } else {
    groupLimit_.t_level = Xbat::Capacity::FLOAT_MIN;
    groupLimit_.v_level = Xbat::Capacity::FLOAT_MIN;
    groupLimit_.v_avg_diff_mv = -9999;
    groupLimit_.v_range_mv = -9999;
  }
  groupLimit_.r_rate_max = r_rate_max;
  groupLimit_.r_max = r_max;
  groupLimit_.r_min = r_min;
  groupLimit_.v_max_index = v_max_index;
  groupLimit_.v_min_index = v_min_index;
  groupLimit_.t_max_index = t_max_index;
  groupLimit_.t_min_index = t_min_index;
  groupLimit_.r_max_index = r_max_index;
  groupLimit_.r_min_index = r_min_index;
}

static float i_legal = ERROR_DATA_VALUE;
static float v_legal = ERROR_DATA_VALUE;
  //获取组相关数据（标准容量，组电流，组电压，单体最低电压，单体最高温度, 平均电压, 平均温度, 内阻变化率最大值, 温度最小,内组最大）
tuple<float, float, float, float, float, float, float, float, float, float> Group::GetDataForCapCheck(){

  if(groupIValue_ > ERROR_DATA_VALUE){
    i_legal = groupIValue_;
  }
  if(groupVValue_ > ERROR_DATA_VALUE){
    v_legal = groupVValue_;
  }

  return {groupInfo_.std_cap, i_legal, v_legal, groupLimit_.v_min, groupLimit_.t_max, groupLimit_.v_level,
          groupLimit_.t_level, groupLimit_.r_rate_max, groupLimit_.t_min, groupLimit_.r_max};
  // return {groupInfo_.std_cap, groupIValue_, groupVValue_, groupLimit_.v_min, groupLimit_.t_max, groupLimit_.v_level, groupLimit_.t_level, groupLimit_.r_rate_max, groupLimit_.t_min, groupLimit_.r_max};
}

void Group::InitShm(){
  mSnapshot_ = GetShm("group_shm");
  if(nullptr == mSnapshot_){
    SPDLOG_ERROR("share memory get failed");
    return;
  }

  mSnapshot_->SetOption("/dev/shm/", 1, SHM_BUF_DEFAULT_SIZE);
  if (mSnapshot_->Open() < 0) {
    SPDLOG_ERROR("InitShm open failed");
    return;
  }
  SPDLOG_INFO("InitShm open success");
}

void Group::RefreshShm(){
  loopcount ++;
  if (loopcount > INT32_MAX){
    loopcount = 0;
  }
  if(loopcount % 600 != 0){     //120s one time
    return;
  }
  // SPDLOG_TRACE("------------02 in refresh shm groupIndex_:{0}  gi:{1}  gv:{2} ", groupIndex_, groupIValue_, groupVValue_);
  if(nullptr == mSnapshot_){
    SPDLOG_ERROR("RefreshShm failed, mSnapshot_ is null");
    return;
  }
  memset(buffer_, 0, SNAPSHORT_SIZE_GROUP);
  int pos = 0;
  int32_t tmp = groupIValue_ * STORE_FAC;
  memcpy(buffer_ + pos, &tmp, 4);
  pos += 4;
  tmp = groupVValue_ * STORE_FAC;
  memcpy(buffer_ + pos, &tmp, 4);
  pos += 4;
  tmp = remainVolume_ * STORE_FAC;
  memcpy(buffer_ + pos, &tmp, 4);
  pos += 4;
  tmp = remainTime_ * STORE_FAC;
  memcpy(buffer_ + pos, &tmp, 4);
  pos += 4;
  int bcount = batterys_.size();
  memcpy(buffer_ + pos, &bcount, 4);
  pos += 4;

  //SPDLOG_TRACE("shm_refresh group data end groupIndex_:{0} pos:{1} bcount:{2}  bsize:{3}",groupIndex_, pos, bcount, sizeof(BatInfoUnit));
  BatInfoUnit batSnap;
  memset(&batSnap, 0, sizeof(BatInfoUnit));
  bcount = 0;
  for (auto bat : batterys_) {
    if(nullptr == bat){
      SPDLOG_ERROR("Refresh shm failed because bat nullptr");
      return;
    }
    batSnap.batIndex = bat->batIndex_;
    batSnap.vValue = bat->vValue_ * STORE_FAC;
    batSnap.rValue = bat->rValue_* STORE_FAC;
    batSnap.tValue = bat->tValue_* STORE_FAC;
    batSnap.tRate = bat->tRate_* STORE_FAC;
    batSnap.vEquilibrium = bat->vEquilibrium_* STORE_FAC;
    batSnap.rEquilibrium = bat->rEquilibrium_* STORE_FAC;
    batSnap.rRate = bat->rRate_* STORE_FAC;
    batSnap.remainVolume = bat->remainVolume_* STORE_FAC;
    batSnap.remainTime = bat->remainTime_* STORE_FAC;
    batSnap.soh = bat->soh_* STORE_FAC;
    memcpy(buffer_ + pos, &batSnap, sizeof(BatInfoUnit));

    bcount +=1;
    // SPDLOG_TRACE("------> shm_refresh groupIndex_:{0} bidx:{1} v:{2} r:{3} t:{4}  batIndex:{5} pos:{6}",
    // groupIndex_,bat->batIndex_, bat->vValue_, bat->rValue_, bat->tValue_, bat->batIndex_, pos);
    pos +=  sizeof(BatInfoUnit);
  }

  int32_t offset = groupIndex_ * SNAPSHORT_SIZE_GROUP;
  // SPDLOG_TRACE("shm_refresh data offset:{0}  pos:{1}", offset, pos);
  if(nullptr != mSnapshot_){
    mSnapshot_->Clear(offset, pos);
    int ret = mSnapshot_->Push(buffer_ , offset, pos);
    if(0!=ret){
      SPDLOG_TRACE("Refresh data push error ret:{0}", ret);
    }
  }
}

void Group::ReadShm(){
  if(nullptr == mSnapshot_){
    SPDLOG_ERROR("ReadShm failed, mSnapshot_ is null");
    return;
  }
  memset(buffer_, 0, SNAPSHORT_SIZE_GROUP);
  int32_t offset = groupIndex_ * SNAPSHORT_SIZE_GROUP;
  int32_t size = 0;
  // SPDLOG_TRACE("<------ in readshm before pop group:{0}", groupIndex_);
  int ret = mSnapshot_->Pop(buffer_ , offset, size);
  // SPDLOG_TRACE("<------ in readshm pop ret:{0} size:{1}  offset:{2}", ret, size, offset);
  if(ret < 0){
    SPDLOG_ERROR("Read shm failed, shm pop return:{0}", ret);
    return;
  }
  int pos = 0;
  int32_t tmp = 0;
  int32_t tmp_thres = ERROR_DATA_VALUE * STORE_FAC;
  auto Legal = [&]()->bool {
    if(0 == tmp || tmp < tmp_thres){
      return false;
    }
    return true;
  };

  memcpy(&tmp, buffer_+ pos, 4);
  // SPDLOG_TRACE("<------ read gi tmp:{0}", tmp);
  if(true == Legal()){
    groupIValue_ = (float)tmp / STORE_FAC;
  }

  pos += 4;
  memcpy(&tmp, buffer_+ pos, 4);
  // SPDLOG_TRACE("<------ read gv tmp:{0}", tmp);
  if(true == Legal()){
    groupVValue_ = (float)tmp / STORE_FAC;
  }

  pos += 4;
  memcpy(&tmp, buffer_+ pos, 4);
  if(true == Legal()){
    remainVolume_ = tmp / STORE_FAC;
  }

  pos += 4;
  memcpy(&tmp, buffer_+ pos, 4);
  if(true == Legal()){
    remainTime_ = tmp / STORE_FAC;
  }

  pos += 4;
  memcpy(&tmp, buffer_+ pos, 4);
  int bcount = tmp;

  BatInfoUnit batSnap;
  pos += 4;

  SPDLOG_TRACE("<------ shm_read groupIndex_:{0} pos:{1} bcount:{2}",groupIndex_, pos, bcount);
  for(int i=0; i< bcount; i++){
    memset(&batSnap, 0, sizeof(BatInfoUnit));
    memcpy(&batSnap, buffer_+pos, sizeof(BatInfoUnit));
    // SPDLOG_TRACE("<------ shm read bat in for pos:{0} batidx:{1}", pos, batSnap.batIndex);
    auto bat = GetBattery(batSnap.batIndex);
    if(nullptr == bat){
      SPDLOG_ERROR("Read shm find bat failed, this shm will be droped, batidx:{0}", batSnap.batIndex);
      return;
    }
    bat->InitValue(batSnap);
    SPDLOG_TRACE("<------ shm_read groupIndex_:{0} idx:{1} v:{2} r:{3} t:{4} ",
      groupIndex_, batSnap.batIndex, batSnap.vValue, batSnap.rValue, batSnap.tValue);

    pos += sizeof(BatInfoUnit);
  }

//code blew for test
  // SPDLOG_TRACE("+++++++++ after init gno:{0} gi:{1} gv:{2} rv:{3} rt:{4}",  groupIndex_, groupIValue_, groupVValue_,remainVolume_, remainTime_);
  // for(int i=0; i< bcount; i++){
  //   auto bat = GetBattery(i+1);
  //   if(nullptr == bat){
  //     SPDLOG_ERROR("Read shm find bat failed, this shm will be droped, batidx:{0}", batSnap.batIndex);
  //     return;
  //   }
  //   SPDLOG_TRACE("after init bat:{0} v:{1} r:{2} tv:{3} tr:{4}",  i+1, bat->vValue_, bat->rValue_, bat->tValue_, bat->tRate_);
  //  }
}

}  // namespace Xbat
