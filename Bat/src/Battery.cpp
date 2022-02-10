#include <Battery.h>
#include <Monitor/MetricManager.h>
#include <Transfer/XbusManager.h>
#include <UtilString.h>

using namespace Xbat::Transfer;
namespace Xbat {

Battery::Battery(int port, int group, int addr, int batIndex, float fR,
                 float fR_base, int pushTime, float allVolume, int allTime)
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
  } else {
    vValue_ = INIT_DATA_VALUE;
    tValue_ = INIT_DATA_VALUE;
    vEquilibrium_ = INIT_DATA_VALUE;
  }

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
  return {vValue_,          tValue_,           rValue_,
          lastMeasureTime_, lastMeasureRTime_, rUpdate};
}

tuple<float, int, int> Battery::GetRemainData() {
  return {remainVolume_, remainTime_, soh_};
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
      sensor->AddTrans(
          group_, std::dynamic_pointer_cast<Transaction>(shared_from_this()));
      sensor_ = sensor;
    }
  }
  return sensor;
}

void Battery::InitTelemetry() {
  string pid = "0_" + to_string(group_ + 1);
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_1",
               "第" + to_string(batIndex_) + "节电压", "float", "V",
               [&]() -> shared_ptr<Metric> {
                 if (vValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(vValue_, 1);
                 }
                 return make_shared<Metric>(vValue_, 30);
               });

  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_2",
               "第" + to_string(batIndex_) + "节内阻", "float", "mhm",
               [&]() -> shared_ptr<Metric> {
                 if (rValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(rValue_, 1);
                 }
                 return make_shared<Metric>(rValue_, 30);
               });

  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_3",
               "第" + to_string(batIndex_) + "节温度", "float", "℃",
               [&]() -> shared_ptr<Metric> {
                 if (tValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(tValue_, 1);
                 }
                 return make_shared<Metric>(tValue_, 30);
               });
  //添加测点，注意分段id编码规则
  // SOC
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_4",
               "第" + to_string(batIndex_) + "节剩余容量", "float", "as",
               [&]() -> shared_ptr<Metric> {
                 if (tValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(remainVolume_, 1);
                 }
                 return make_shared<Metric>(remainVolume_, 30);
               });
  // soh
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_5",
               "第" + to_string(batIndex_) + "节健康度", "int", "%",
               [&]() -> shared_ptr<Metric> {
                 if (tValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(soh_, 1);
                 }
                 return make_shared<Metric>(soh_, 30);
               });

  // ALARM_V_FC_TOO_LARGE  浮充电压过大
  AddTelemetry(pid, "1_" + to_string(batIndex_) + "_6",
               "第" + to_string(batIndex_) + "节浮充电压过大", "int", "",
               [&]() -> shared_ptr<Metric> {
                 if (tValue_ > ERROR_DATA_VALUE + 1) {
                   return make_shared<Metric>(soh_, 1);
                 }
                 return make_shared<Metric>(soh_, 30);
               });
}

void Battery::AddTelemetry(string pid, string id, string name, string vtype,
                           string unit, function<shared_ptr<Metric>()> getter) {
  auto telem = std::make_shared<Telemetry>(pid, id, name, vtype, unit, getter);
  mpTelemetry_[id] = telem;
  MetricManager::GetInstance().AddTelemetry(telem);
}

}  // namespace Xbat
