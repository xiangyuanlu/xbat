#include <Battery.h>
#include <Monitor/MetricManager.h>
#include <Transfer/XbusManager.h>
#include <UtilString.h>
#include <spdlog/spdlog.h>

using namespace Xbat::Transfer;
namespace Xbat {

Battery::Battery(int port, int group, int addr, int batIndex, float fR, float fR_base, int pushTime, float allVolume,
                 int allTime)
    : port_(port),
      group_(group),
      addr_(addr),
      batIndex_(batIndex),
      fRBase_(fR_base),
      valuePushMax_(pushTime),
      allDischargeVolume_(allVolume),
      allDischargeTime_(allTime) {
  vValue_ = INIT_DATA_VALUE;
  tValue_ = INIT_DATA_VALUE;
  rValue_ = fR > 0.1 ? fR : INIT_DATA_VALUE;

  vEquilibrium_ = INIT_DATA_VALUE;
  rEquilibrium_ = INIT_DATA_VALUE;
  rRate_ = INIT_DATA_VALUE;

  remainVolume_ = INIT_DATA_VALUE;
  remainTime_ = INIT_DATA_VALUE;
  soh_ = INIT_DATA_VALUE;

  lastMeasureTime_ = 0;
  lastMeasureRTime_ = 0;
  rValueUpdate_ = false;
  SPDLOG_DEBUG("battery_index:{0}", batIndex_);
  InitTelemetry();
  // sigslot
}

Battery::~Battery() {}

json Battery::GetInfo() {
  json js;
  json nul;

  auto checkFloatData = [&](const string keyStr, float value, int bit) {
    if (value <= ERROR_DATA_VALUE + 1) {
      js[keyStr] = nul;
    } else {
      js[keyStr] = Util::UtilString::FloatToString(value, bit);
    }
  };

  js["group"] = group_;
  js["bat_index"] = batIndex_;
  checkFloatData("voltage", vValue_, 3);
  checkFloatData("temperature", tValue_, 1);
  checkFloatData("r", rValue_, 2);
  checkFloatData("r_equilibrium", rEquilibrium_, 2);
  checkFloatData("r_rate", rRate_, 1);
  checkFloatData("v_equilibrium", vEquilibrium_, 2);
  checkFloatData("t_rate", tRate_, 2);  //增加温度变化率

  if (remainVolume_ >= 0) {
    js["remain_volume"] = remainVolume_;
    js["soh"] = soh_;
  } else {
    js["remain_volume"] = "-";
    js["soh"] = "-";
  }
  js["time"] = lastMeasureTime_;
  return js;
}

void Battery::Start() { Invalidate(1); }

void Battery::Stop() {
  for (auto tele : mpTelemetry_) {
    MetricManager::GetInstance().DelTelemetry(tele.second);
  }
}

//更新metric
int Battery::Invalidate(int mod) {
  auto sensor = GetSensor();
  if (sensor) {
    vValue_ = sensor->GetValueV();
    tValue_ = sensor->GetValueT();
    lastMeasureTime_ = sensor->GetLastMsTime();

    float r = sensor->GetValueR();
    if (r > INIT_DATA_VALUE + 0.1) {  //内阻为非初始值
      rValue_ = r;
    }
    if (rValue_ > 0) {
      rRate_ = fabs((rValue_ - fRBase_) * 100 / fRBase_);
    } else {
      rRate_ = ERROR_DATA_VALUE;
      rEquilibrium_ = ERROR_DATA_VALUE;
    }

    if (vValue_ <= INIT_DATA_VALUE + 0.1) {
      vEquilibrium_ = ERROR_DATA_VALUE;
    }

    if (lastMeasureRTime_ > 0 && lastMeasureRTime_ < sensor->GetLastMsRTime()) {
      rValueUpdate_ = true;
    }
    lastMeasureRTime_ = sensor->GetLastMsRTime();
    tRate_ = sensor->GetValueTCR();
  } else {
    vValue_ = INIT_DATA_VALUE;
    tValue_ = INIT_DATA_VALUE;
    vEquilibrium_ = INIT_DATA_VALUE;
    tRate_ = INIT_DATA_VALUE;
  }
  SPDLOG_DEBUG("battery_data index:{0}, v:{1}, r:{2}, equ:{3}, rate:{4}", batIndex_, vValue_, rValue_, rEquilibrium_,
               rRate_);
  //采集结果返回，所有的北向标量测点都会更新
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
  return 0;
}

tuple<float, float, float, int, int, bool> Battery::GetMeasureData() {
  if (vValue_ <= ERROR_DATA_VALUE + 0.1 && tValue_ <= ERROR_DATA_VALUE + 0.1) {
    GetSensor();
  }
  bool rUpdate = rValueUpdate_;
  if (rValueUpdate_) {
    rValueUpdate_ = false;
  }
  return {vValue_, tValue_, rValue_, lastMeasureTime_, lastMeasureRTime_, rUpdate};
}

tuple<float, int, int> Battery::GetRemainData() { return {remainVolume_, remainTime_, soh_}; }

int Battery::GetPort() { return port_; }

int Battery::GetAddr() { return addr_; }

shared_ptr<Sensor> Battery::GetSensor() {
  auto sensor = sensor_.lock();
  if (sensor == nullptr) {
    shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port_);
    sensor = xbus->GetSensor(addr_);
    if (sensor != nullptr) {
      //            sensor->SetGroup(group_);
      sensor->AddTrans(group_, std::dynamic_pointer_cast<Transaction>(shared_from_this()));
      sensor_ = sensor;
    }
  }
  return sensor;
}

void Battery::SetAlarm(AlarmType type, bool alarm) {
  std::string t_id = "2_" + to_string(batIndex_);
  switch (type) {
    case ALARM_V_FC_TOO_LARGE:
      v_fc_too_large_ = alarm;
      t_id += "_1";
      break;
    case ALARM_V_FC_TOO_SMALL:
      v_fc_too_small_ = alarm;
      t_id += "_2";
      break;
    case ALARM_V_CHARGE_TOO_LARGE:
      v_charge_too_large_ = alarm;
      t_id += "_3";
      break;
    case ALARM_V_DISCHARGE_TOO_SMALL:
      v_discharge_too_small_ = alarm;
      t_id += "_4";
      break;
    case ALARM_T_BATTERY_TOO_LARGE:
      t_too_large_ = alarm;
      t_id += "_5";
      break;
    case ALARM_T_BATTERY_TOO_SMALL:
      t_too_small_ = alarm;
      t_id += "_6";
      break;
    case ALARM_V_EQUILIBRIUM_TOO_LARGE:
      v_equilibrium_too_large_ = alarm;
      t_id += "_7";
      break;
    case ALARM_R_EQUILIBRIUM_TOO_LARGE:
      r_equilibrium_too_large_ = alarm;
      t_id += "_8";
      break;
    case ALARM_R_CHANGE_TOO_LARGE:
      r_change_too_large_ = alarm;
      t_id += "_9";
      break;
    case ALARM_T_CHARGE_TOO_LARGE:
      t_change_too_large_ = alarm;
      t_id += "_10";
      break;

    default:
      break;
  }
  if (0 == mpTelemetry_.count(t_id)) {
    return;
  }
  auto tele = mpTelemetry_.at(t_id);
  auto m = tele->GetterMetric();
  if (m != nullptr) {
    MetricManager::GetInstance().AddMetric(m);
  }
}

void Battery::InitTelemetry() {
  string pid = "0_" + to_string(group_ + 1);
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_1", "第" + to_string(batIndex_) + "节电压", "float", "V",
               [&]() -> shared_ptr<Metric> {
                 if (vValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(vValue_, 1);
                 }
                 return make_shared<Metric>(vValue_, 30);
               });

  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_2", "第" + to_string(batIndex_) + "节内阻", "float", "mhm",
               [&]() -> shared_ptr<Metric> {
                 if (rValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(rValue_, 1);
                 }
                 return make_shared<Metric>(rValue_, 30);
               });

  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_3", "第" + to_string(batIndex_) + "节温度", "float", "℃",
               [&]() -> shared_ptr<Metric> {
                 if (tValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(tValue_, 1);
                 }
                 return make_shared<Metric>(tValue_, 30);
               });
  //添加测点，注意分段id编码规则
  // SOC
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_4", "第" + to_string(batIndex_) + "节剩余容量", "float", "as",
               [&]() -> shared_ptr<Metric> {
                 if (remainVolume_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(remainVolume_, 1);
                 }
                 return make_shared<Metric>(remainVolume_, 30);
               });
  // soh
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_5", "第" + to_string(batIndex_) + "节健康度", "int", "%",
               [&]() -> shared_ptr<Metric> {
                 if (soh_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(soh_, 1);
                 }
                 return make_shared<Metric>(soh_, 30);
               });

  // Alarm北向测点,ID从 2 开始编号
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_1", "第" + to_string(batIndex_) + "节浮充电压过高", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (v_fc_too_large_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)v_fc_too_large_, 1);
                 }
                 return make_shared<Metric>((int)v_fc_too_large_, 30);
               });

  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_2", "第" + to_string(batIndex_) + "节浮充电压过低", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (v_fc_too_small_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)v_fc_too_small_, 1);
                 }
                 return make_shared<Metric>((int)v_fc_too_small_, 30);
               });

  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_3", "第" + to_string(batIndex_) + "节充电电压过高", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (v_charge_too_large_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)v_charge_too_large_, 1);
                 }
                 return make_shared<Metric>((int)v_charge_too_large_, 30);
               });

  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_4", "第" + to_string(batIndex_) + "节放电电压过低", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (v_discharge_too_small_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)v_discharge_too_small_, 1);
                 }
                 return make_shared<Metric>((int)v_discharge_too_small_, 30);
               });

  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_5", "第" + to_string(batIndex_) + "节温度过高告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (t_too_large_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)t_too_large_, 1);
                 }
                 return make_shared<Metric>((int)t_too_large_, 30);
               });

  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_6", "第" + to_string(batIndex_) + "节温度过底告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (t_too_small_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)t_too_small_, 1);
                 }
                 return make_shared<Metric>((int)t_too_small_, 30);
               });

  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_7", "第" + to_string(batIndex_) + "节电压均衡度超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (v_equilibrium_too_large_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)v_equilibrium_too_large_, 1);
                 }
                 return make_shared<Metric>((int)v_equilibrium_too_large_, 30);
               });
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_8", "第" + to_string(batIndex_) + "节内阻均衡度超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (r_equilibrium_too_large_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)r_equilibrium_too_large_, 1);
                 }
                 return make_shared<Metric>((int)r_equilibrium_too_large_, 30);
               });
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_9", "第" + to_string(batIndex_) + "节内阻变化率超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (r_change_too_large_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)r_change_too_large_, 1);
                 }
                 return make_shared<Metric>((int)r_change_too_large_, 30);
               });
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_10", "第" + to_string(batIndex_) + "温度变化率超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (t_change_too_large_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>((int)t_change_too_large_, 1);
                 }
                 return make_shared<Metric>((int)t_change_too_large_, 30);
               });
}

void Battery::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                           function<shared_ptr<Metric>()> getter) {
  auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter);
  mpTelemetry_[id] = telem;
  MetricManager::GetInstance().AddTelemetry(telem);
}

}  // namespace Xbat
