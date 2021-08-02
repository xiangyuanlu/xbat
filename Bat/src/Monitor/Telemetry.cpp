#include "Monitor/Telemetry.h"

#include <cinatra/nlohmann_json.hpp>
#include <iostream>

using namespace std;
using json = nlohmann::json;
namespace Xbat {

Telemetry::Telemetry(int group, int addr, int index, string name)
    :group_(group), addr_(addr), index_(index), name_(name){
    attrMod_ = 0;
}


Telemetry::Telemetry(int group, int addr, int index, string name,
        string vType, string unit, function<shared_ptr<Metric>()> getter)
        : group_(group), addr_(addr), index_(index), name_(name),
        vType_(vType), unit_(unit), getter_(getter) {
    attrMod_ = 1;
}

Telemetry::Telemetry(int group, int addr, int index, string name,
        string vType, string unit, function<shared_ptr<Metric>()> getter,
        function<int(string)> setter)
        : group_(group), addr_(addr), index_(index), name_(name),
        vType_(vType), unit_(unit), getter_(getter), setter_(setter) {
    attrMod_ = 2;
}

string Telemetry::ID() {
    return to_string(group_) + "_" + to_string(addr_) + "_" + to_string(index_);
}

int Telemetry::Write(std::string args) {
    if (setter_ != nullptr) {
        return setter_(args);
    }
    return -1;
}

std::shared_ptr<Metric> Telemetry::GetterMetric() {
    if (getter_ == nullptr) return nullptr;
    auto m = getter_();
    if (m != nullptr) {
        m->group_ = group_;
        m->addr_ = addr_;
        m->index_ = index_;
    }
    return m;
}

}