

#pragma once
#include <functional>
#include <memory>
#include <string>

#include "Metric.h"
namespace Xbat {

class Telemetry {
 public:
  Telemetry(std::string pid, std::string id, std::string name, std::function<std::shared_ptr<Metric>()> getter);
  Telemetry(std::string pid, std::string id, std::string name,
            std::string vType, std::string unit,
            std::function<std::shared_ptr<Metric>()> getter);
  Telemetry(std::string pid, std::string id, std::string name,
            std::string vType, std::string unit,
            std::function<std::shared_ptr<Metric>()> getter,
            std::function<int(std::string)> setter);

  std::string ID();
  std::string PID();  // 0_groupId
  std::string Attribute();

  int Write(std::string args);
  std::shared_ptr<Metric> GetterMetric(int pushTime = 0);

  int IsDel();
  void SetName(std::string tName);
  void SetDel();

  void SetBordType(const std::string type) { brdType_ = type; }

 private:
  std::string id_;    //标准化id
  std::string pid_;   //父节点id
  std::string name_;  //测点名称
  std::string brdType_ = "";

  int attrMod_;        //测点类型 0:根节点 1:读测点  2:写测点
  std::string vType_;  //测点值类型
  std::string unit_;   //单位符号
  std::function<std::shared_ptr<Metric>()> getter_;  //测点读取 处理
  std::function<int(std::string)> setter_;           //测点写 处理

  int isDel_ = 0;  //测点是否删除

  std::shared_ptr<Metric> prevMetric = nullptr;  //上次发送测点值
};
}  // namespace Xbat