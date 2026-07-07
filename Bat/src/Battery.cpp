#include <Battery.h>
#include <Monitor/MetricManager.h>
#include <Transfer/XbusManager.h>
#include <UtilString.h>
#include <spdlog/spdlog.h>
#include <cmath>

using namespace Xbat::Transfer;
namespace Xbat {

Battery::Battery(int port, int group, int addr, int batIndex, float fR, float fR_base, int pushTime, float allVolume,
                 int allTime, float fR_init)
    : port_(port),
      group_(group),
      addr_(addr),
      batIndex_(batIndex),
      fRBase_(fR_base),
      valuePushMax_(pushTime),
      allDischargeVolume_(allVolume),
      allDischargeTime_(allTime),
      fRInit_(fR_init) {
  vValue_ = INIT_DATA_VALUE;
  tValue_ = INIT_DATA_VALUE;
  // rValue_ = fR > 0.1 ? fR : INIT_DATA_VALUE;
  rValue_ = fR;
  vEquilibrium_ = INIT_DATA_VALUE;
  rEquilibrium_ = INIT_DATA_VALUE;
  rRate_ = INIT_DATA_VALUE;
  tRate_ = 0.0;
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

json Battery::GetInfo(bool r_only) {
  json js;
  json nul;

  auto checkFloatData = [&](const string keyStr, float value, int bit) {
    if (value <= ERROR_DATA_VALUE + 1) {
      js[keyStr] = "NA";
    } else {
      js[keyStr] = Util::UtilString::FloatToString(value, bit);
    }
  };
  js["group"] = group_;
  js["bat_index"] = batIndex_;
  if(false == r_only){
    checkFloatData("voltage", vValue_, 3);
    checkFloatData("temperature", tValue_, 1);
    checkFloatData("r", rValue_, 2);
    checkFloatData("r_equilibrium", rEquilibrium_, 2);
    checkFloatData("r_rate", rRate_, 1);
    checkFloatData("v_equilibrium", vEquilibrium_, 2);
    checkFloatData("t_rate", tRate_, 2);  //增加温度变化率

    if (remainVolume_ >= 0) {
      js["remain_volume"] = static_cast<int>(remainVolume_);
    } else if (remainVolume_ > INIT_DATA_VALUE) {
      js["remain_volume"] = "NA";
    } else {
        js["remain_volume"] = "-";
    }
    if (soh_ >= 0) {
        js["soh"] = soh_;
    } else if (soh_ > INIT_DATA_VALUE) {
        js["soh"] = "NA";
    } else {
        js["soh"] = "-";
    }
    js["time"] = lastMeasureTime_;
  }else{
    checkFloatData("r", rValue_, 3);
    checkFloatData("r_base", fRBase_, 3);
    checkFloatData("r_init", fRInit_, 3);
  }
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
    tRate_ = sensor->GetValueTCR();
    lastMeasureTime_ = sensor->GetLastMsTime();

    float r = sensor->GetValueR();
    if (r > INIT_DATA_VALUE + 0.1) {  //内阻为非初始值
      rValue_ = r;
    }
    if (rValue_ > 0) {
      if(fabs(fRInit_ -0.0f ) < 0.00005f){
      rRate_ = fabs((rValue_ - fRBase_) * 100 / fRBase_);}
      else{
      rRate_ = fabs((rValue_ - fRInit_) * 100 / fRBase_);
      }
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
  } else {
    // vValue_ = INIT_DATA_VALUE;
    // tValue_ = INIT_DATA_VALUE;
    // vEquilibrium_ = INIT_DATA_VALUE;
    // tRate_ = INIT_DATA_VALUE;
  }
  // SPDLOG_DEBUG("bat group:{0} index:{1}, v:{2}, r:{3}, equ:{4}, rate:{5}, rbase:{6}, rinit:{7}",
  //         group_, batIndex_, vValue_, rValue_, rEquilibrium_, rRate_, fRBase_,fRInit_);
  // SPDLOG_DEBUG("battery_data group:{0} index:{1}, v:{2}, r:{3}, equ:{4}, rate:{5} mode:{6}",
  //         group_, batIndex_, vValue_, rValue_, rEquilibrium_, rRate_, mod);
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

tuple<float, float, float, int, int, bool, float> Battery::GetMeasureData() {
  if (vValue_ <= ERROR_DATA_VALUE + 0.1 && tValue_ <= ERROR_DATA_VALUE + 0.1) {
    GetSensor();
  }
  bool rUpdate = rValueUpdate_;
  if (rValueUpdate_) {
    rValueUpdate_ = false;
  }
  return {vValue_, tValue_, rValue_, lastMeasureTime_, lastMeasureRTime_, rUpdate, tRate_};
}

static float v_legal = ERROR_DATA_VALUE;
static float t_legal = ERROR_DATA_VALUE;
static float r_legal = ERROR_DATA_VALUE;

tuple<float, float, float, int, int, bool, float> Battery::GetLegalMeasureData(){
  if(vValue_ > ERROR_DATA_VALUE){
    v_legal = vValue_;
  }
  if(tValue_ > ERROR_DATA_VALUE){
    t_legal = tValue_;
  }
  if(rValue_ > ERROR_DATA_VALUE){
    r_legal = rValue_;
  }
  bool rUpdate = rValueUpdate_;
  if (rValueUpdate_) {
    rValueUpdate_ = false;
  }
  return {v_legal, t_legal, r_legal, lastMeasureTime_, lastMeasureRTime_, rUpdate, tRate_};
}

tuple<float, int, int> Battery::GetRemainData() {
    if (remainVolume_ >= 0) {
        return {remainVolume_, remainTime_, soh_};
    }
    return {NOT_SUPPORT_DATA_VALUE, NOT_SUPPORT_DATA_VALUE, NOT_SUPPORT_DATA_VALUE};
}

tuple<float, float, float, float> Battery::GetCalcData(){
    return{vEquilibrium_, fRBase_, rRate_, rEquilibrium_};
}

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
  switch (type) {
    case ALARM_V_FC_TOO_LARGE:
      v_fc_too_large_ = alarm;
      break;
    case ALARM_V_FC_TOO_SMALL:
      v_fc_too_small_ = alarm;
      break;
    case ALARM_V_CHARGE_TOO_LARGE:
      v_charge_too_large_ = alarm;
      break;
    case ALARM_V_DISCHARGE_TOO_SMALL:
      v_discharge_too_small_ = alarm;
      break;
    case ALARM_T_BATTERY_TOO_LARGE:
      t_too_large_ = alarm;
      break;
    case ALARM_T_BATTERY_TOO_SMALL:
      t_too_small_ = alarm;
      break;
    case ALARM_V_EQUILIBRIUM_TOO_LARGE:
      v_equilibrium_too_large_ = alarm;
      break;
    case ALARM_R_EQUILIBRIUM_TOO_LARGE:
      r_equilibrium_too_large_ = alarm;
      break;
    case ALARM_R_CHANGE_TOO_LARGE:
      r_change_too_large_ = alarm;
      break;
    case ALARM_T_CHARGE_TOO_LARGE:
      t_change_too_large_ = alarm;
      break;

    default:
      break;
  }
}

  void Battery::SetRInit(float r, bool one_key){
    if( false == one_key){
      fRInit_ = r;
    }else{
      if (rValue_ > ERROR_DATA_VALUE + 1 && fabs(rValue_ -0.0f ) > 0.00005f ){
        fRInit_ = rValue_;
      }else{
        fRInit_ = fRBase_;
      }
    }
  }

  tuple<float, float, float> Battery::GetRInfo(){
    return {fRBase_, fRInit_,rValue_};
  }

void Battery::InitTelemetry() {
  string pid = "0_" + to_string(group_ + 1);
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_1", "第" + to_string(batIndex_) + "节电压", "float", "V",
               [&]() -> shared_ptr<Metric> {
                 if (vValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(vValue_, 1);
                 }
                 return make_shared<Metric>(vValue_, 0);
               });

  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_2", "第" + to_string(batIndex_) + "节内阻", "float", "mhm",
               [&]() -> shared_ptr<Metric> {
                 if (rValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(rValue_, 1);
                 }
                 return make_shared<Metric>(rValue_, 0);
               });

  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_3", "第" + to_string(batIndex_) + "节温度", "float", "℃",
               [&]() -> shared_ptr<Metric> {
                 if (tValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(tValue_, 1);
                 }
                 return make_shared<Metric>(tValue_, 0);
               });
    AddTelemetry(pid, "1_" + to_string(batIndex_) + "_4", "第" + to_string(batIndex_) + "节温度变化率", "float", "℃/S",
                 [&]() -> shared_ptr<Metric> {
                     return make_shared<Metric>(tRate_, 1);
                 });
  //添加测点，注意分段id编码规则
  // SOC
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_5", "第" + to_string(batIndex_) + "节剩余容量", "float", "%",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>(remainVolume_, 1);
               });
  // soh
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_6", "第" + to_string(batIndex_) + "节健康度", "int", "%",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>(soh_, 1);
               });
  // 电压均衡度
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_7", "第" + to_string(batIndex_) + "节电压均衡度", "float", "%",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>(vEquilibrium_, 1);
               });
    // 内阻变化率
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_8", "第" + to_string(batIndex_) + "节内阻变化率", "float", "%",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>(rRate_, 1);
               });
    // 内阻均衡度
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_9", "第" + to_string(batIndex_) + "节内阻均衡度", "float", "%",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>(rEquilibrium_, 1);
               });
  // Alarm北向测点,ID从 2 开始编号
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_1", "第" + to_string(batIndex_) + "节电压状态", "int", "",
               [&]() -> shared_ptr<Metric> {
                   int alarmStatus = 0;
                   alarmStatus = v_fc_too_large_ ? 1 : alarmStatus;
                   alarmStatus = v_fc_too_small_ ? 2 : alarmStatus;
                   alarmStatus = v_charge_too_large_ ? 3 : alarmStatus;
                   alarmStatus = v_discharge_too_small_ ? 4 : alarmStatus;
                   return make_shared<Metric>((int)alarmStatus, 1);
               });
    AddTelemetry(pid, "2_" + to_string(batIndex_) + "_2", "第" + to_string(batIndex_) + "节温度状态", "int", "",
                 [&]() -> shared_ptr<Metric> {
                     int alarmStatus = 0;
                     alarmStatus = t_too_large_ ? 1 : alarmStatus;
                     alarmStatus = t_too_small_ ? 2 : alarmStatus;
                     return make_shared<Metric>((int)alarmStatus, 1);
                 });

  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_3", "第" + to_string(batIndex_) + "节电压均衡度超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>((int)v_equilibrium_too_large_, 1);
               });
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_4", "第" + to_string(batIndex_) + "节内阻均衡度超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>((int)r_equilibrium_too_large_, 1);
               });
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_5", "第" + to_string(batIndex_) + "节内阻变化率超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>((int)r_change_too_large_, 1);
               });
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_6", "第" + to_string(batIndex_) + "节温度变化率超限告警", "int", "",
               [&]() -> shared_ptr<Metric> {
                   return make_shared<Metric>((int)t_change_too_large_, 1);
               });
  AddTelemetry(pid, "2_" + to_string(batIndex_) + "_7", "第" + to_string(batIndex_) + "节告警位打包寄存器", "int", "",
               [&]() -> shared_ptr<Metric> {
                   int alarmStatus = 0;
                   alarmStatus |= t_change_too_large_ ? 1 : 0;
                   alarmStatus |= r_change_too_large_ ? (1 << 1) : 0;
                   alarmStatus |= v_equilibrium_too_large_ ? (1 << 2) : 0;
                   alarmStatus |= r_equilibrium_too_large_ ? (1 << 3) : 0;
                   int commAlarm = AlarmManager::GetInstance().GetAlarmSize(port_, addr_, ALARM_BAT_COMMUNICATION_EXCEPTION);
                   alarmStatus |= (commAlarm > 0) ? (1 << 4) : 0;
                   return make_shared<Metric>(alarmStatus, 1);
               });
}

void Battery::AddTelemetry(string pid, string id, string name, string vtype, string unit,
                           function<shared_ptr<Metric>()> getter) {
  auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter);
  mpTelemetry_[id] = telem;
  MetricManager::GetInstance().AddTelemetry(telem);
}

void Battery::InitValue(BatInfoUnit &binfo){

  int32_t tmp_thres = ERROR_DATA_VALUE * STORE_FAC;
  auto Legal = [&](int32_t tmp)->bool {
    if(0 == tmp || tmp < tmp_thres){
      return false;
    }
    return true;
  };

  auto sensor = GetSensor();
  if (sensor) {
    sensor->InitBatData((float)binfo.vValue / STORE_FAC, (float)binfo.tValue / STORE_FAC,
            (float)binfo.rValue / STORE_FAC, (float)binfo.tRate / STORE_FAC);
  }
  if(true == Legal(binfo.vValue))           {vValue_ = (float)binfo.vValue / STORE_FAC;}
  if(true == Legal(binfo.rValue))           {rValue_ = (float)binfo.rValue / STORE_FAC;}
  if(true == Legal(binfo.tValue))           {tValue_ = (float)binfo.tValue / STORE_FAC;}
  if(true == Legal(binfo.tRate))            {tRate_ = (float)binfo.tRate / STORE_FAC;}
  if(true == Legal(binfo.vEquilibrium))     {vEquilibrium_ = (float)binfo.vEquilibrium / STORE_FAC;}
  if(true == Legal(binfo.rEquilibrium))     {rEquilibrium_ = (float)binfo.rEquilibrium / STORE_FAC;}
  if(true == Legal(binfo.rRate))            {rRate_ = (float)binfo.rRate / STORE_FAC;}
  if(true == Legal(binfo.remainVolume))     {remainVolume_ = (float)binfo.remainVolume / STORE_FAC;}
  if(true == Legal(binfo.remainTime))       {remainTime_ = (float)binfo.remainTime / STORE_FAC;}
  if(true == Legal(binfo.soh))              {soh_ = (float)binfo.soh / STORE_FAC;}
}

}  // namespace Xbat
