

#pragma once
#include <functional>
#include <memory>
#include <string>

#include "Metric.h"
namespace Xbat {

class Telemetry {
public:
    Telemetry(int group, int addr, int index, std::string name);
    Telemetry(int group, int addr, int index, std::string name,
              std::string vType, std::string unit,
              std::function<std::shared_ptr<Metric>()> getter);
    Telemetry(int group, int addr, int index, std::string name,
              std::string vType, std::string unit,
              std::function<std::shared_ptr<Metric>()> getter,
              std::function<int(std::string)> setter);

    std::string ID();
    int Write(std::string args);
    std::shared_ptr<Metric> GetterMetric();
private:
    int group_;//组号
    int addr_;//电池号
    int index_;//测点序号
    std::string name_;//测点名称

    int attrMod_;//测点类型 0:根节点 1:读测点  2:写测点
    std::string vType_;//测点值类型
    std::string unit_;//单位符号
    std::function<std::shared_ptr<Metric>()> getter_;//测点读取 处理
    std::function<int(std::string)> setter_;//测点写 处理
};
}