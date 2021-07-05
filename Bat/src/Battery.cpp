#include <Battery.h>
#include <Transfer/XbusManager.h>

using namespace Xbat::Transfer;
namespace Xbat {

Battery::Battery(int port, int group, int addr, float fR):
        port_(port), group_(group), addr_(addr), fR_(fR) {
    std::cout<<"Battery init"<<std::endl;
    fV_ = INIT_DATA_VALUE;
    fT_ = INIT_DATA_VALUE;

    lastMeasureTime_ = 0;
}

Battery::~Battery() {

}

json Battery::GetInfo() {
    json js;
    return js;
}

void Battery::Start() {
    GetSensor();
}

void Battery::Stop() {
    auto sensor = GetSensor();
    if (sensor != nullptr) {
        sensor->SetGroup(-1);
    }
}

int Battery::Invalidate() {
    auto sensor = GetSensor();
    fV_ = sensor->GetValueV();
    fR_ = sensor->GetValueR();
    fT_ = sensor->GetValueT();

    lastMeasureTime_ = sensor->GetLastMsTime();
    return 0;
}

shared_ptr<Sensor> Battery::GetSensor() {
    auto sensor = sensor_.lock();
    if (sensor == nullptr) {
        shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port_);
        sensor = xbus->GetSensor(addr_);
        if (sensor != nullptr) {
            sensor->SetGroup(group_);
            sensor->AddTrans(std::dynamic_pointer_cast<Transaction>(shared_from_this()));
            sensor_ = sensor;
        }
    }
    return sensor;
}

int Battery::GetPort() {
    return port_;
}

int Battery::GetAddr() {
    return addr_;
}

}

