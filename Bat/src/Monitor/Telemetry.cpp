#include "Monitor/Telemetry.h"

#include <cinatra/nlohmann_json.hpp>
#include <cmath>
#include <iostream>

using namespace std;
using json = nlohmann::json;
namespace Xbat {

Telemetry::Telemetry(string pid, string id, string name, std::function<std::shared_ptr<Metric>()> getter)
    : pid_(pid), id_(id), name_(name), getter_(getter) {
  attrMod_ = 0;
}

Telemetry::Telemetry(string pid, string id, string name, string vType,
                     string unit, function<shared_ptr<Metric>()> getter)
    : pid_(pid),
      id_(id),
      name_(name),
      vType_(vType),
      unit_(unit),
      getter_(getter) {
  attrMod_ = 1;
}

Telemetry::Telemetry(string pid, string id, string name, string vType,
                     string unit, function<shared_ptr<Metric>()> getter,
                     function<int(string)> setter)
    : pid_(pid),
      id_(id),
      name_(name),
      vType_(vType),
      unit_(unit),
      getter_(getter),
      setter_(setter) {
  attrMod_ = 2;
}

string Telemetry::ID() {  //标准id
  if (pid_ == "project_root" ||  "orphan" == pid_) {
    return id_;
  }
  return pid_ + "_" + id_;
}

std::string Telemetry::PID() {  //父节点id（mqtt）
  return pid_;
}

int Telemetry::Write(std::string args) {
  if (setter_ != nullptr) {
    return setter_(args);
  }
  return -1;
}

std::shared_ptr<Metric> Telemetry::GetterMetric(int pushTime) {
  if (getter_ == nullptr) return nullptr;
  auto m = getter_();
  if (m != nullptr) {
    m->id_ = ID();
  } else {
    return nullptr;
  }

  if (pushTime == 0 || prevMetric == nullptr) {
    prevMetric = m;
    return m;
  } else {
    if (1 == m->valType_) {
      if ((std::abs(m->time_ - prevMetric->time_) > pushTime) ||
          std::fabs(m->val_.floatVal - prevMetric->val_.floatVal) > 0.00001) {
        prevMetric = m;
        return m;
      }
    } else if(0 == m->valType_) {
      if ((std::abs(m->time_ - prevMetric->time_) > pushTime) ||
          std::abs(m->val_.intVal - prevMetric->val_.intVal) > 0) {
        prevMetric = m;
        return m;
      }
    }else if(2 == m->valType_){
      if ((std::abs(m->time_ - prevMetric->time_) > pushTime) ||
      (m->strVal != prevMetric->strVal))
        prevMetric = m;
        return m;
      }
    }

    return nullptr;
}

string Telemetry::Attribute() {
  if (attrMod_ == 0) {
    json js;
    js["name"] = name_;
    js["ci_type"] = "2";
    if (brdType_.empty() == false) {
      js["device_type"] = brdType_;
    }
    js["event_rules"] = json::array();
    return js.dump();
  } else if (attrMod_ == 1) {
    json js;
    js["name"] = name_;
    js["ci_type"] = "3";
    js["spot_type"] = id_.substr(0, 1);  // 1(测点标准id 不含设备id)
    js["access"] = "r";
    js["data_source"] = "0";
    js["event_rules"] = json::array();
    js["id"] = id_;
    js["map_ids"] = id_;
    js["precision"] = "";
    if (vType_ == "float") {
      js["precision"] = "2";
    }

    js["unit"] = unit_;
    js["value_type"] = vType_;

    return js.dump();
  } else if (attrMod_ == 2) {
    json js;
    js["name"] = name_;
    js["ci_type"] = "3";
    js["spot_type"] = "3";
    if (getter_ == nullptr) {
      js["access"] = "w";
    } else {
      js["access"] = "rw";
    }

    js["data_source"] = "0";
    js["event_rules"] = json::array();
    js["id"] = id_;
    js["map_ids"] = id_;
    js["precision"] = "";
    if (vType_ == "float") {
      js["precision"] = "2";
    }

    js["unit"] = unit_;
    js["value_type"] = vType_;

    return js.dump();
  }
  return "{}";
}

void Telemetry::SetName(string tName) { name_ = tName; }

void Telemetry::SetDel() { isDel_ = 1; }

int Telemetry::IsDel() { return isDel_; }

}  // namespace Xbat