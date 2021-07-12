#include <Battery.h>
#include <Transfer/XbusManager.h>

using namespace Xbat::Transfer;
namespace Xbat {

Battery::Battery(int port, int group, int addr, int batIndex, float fR, float fR_base):
        port_(port), group_(group), addr_(addr), batIndex_(batIndex), fR_(fR), fRBase_(fR_base) {
    std::cout<<"Battery init"<<std::endl;
    fV_ = INIT_DATA_VALUE;
    fT_ = INIT_DATA_VALUE;
    fR_ = fR_ > 0.1 ? fR_ : INIT_DATA_VALUE;

    vEquilibrium_ = INIT_DATA_VALUE;
    rEquilibrium_ = INIT_DATA_VALUE;
    rRate_ = INIT_DATA_VALUE;

    lastMeasureTime_ = 0;
}

Battery::~Battery() {

}

json Battery::GetInfo() {
    json js;
    json nul;

    auto checkFloatData = [&](const string keyStr, float value) {
        if (value <= ERROR_DATA_VALUE+1) {
            js[keyStr] = nul;
        } else {
            js[keyStr] = value;
        }
    };

    js["group"] = group_;
    js["bat_index"] = batIndex_;
    checkFloatData("voltage", fV_);
    checkFloatData("temperature", fT_);
    checkFloatData("r", fR_);
    checkFloatData("r_equilibrium", rEquilibrium_);
    checkFloatData("r_rate", rRate_);
    checkFloatData("v_equilibrium", vEquilibrium_);

    if (true) {
        js["remain_volume"] = "-";
        js["soh"] = "-";
    } else {

    }
    js["time"] = lastMeasureTime_;
    return js;
}

void Battery::Start() {
    GetSensor();
}

void Battery::Stop() {

}

int Battery::Invalidate() {
    auto sensor = GetSensor();
    if (sensor) {
        fV_ = sensor->GetValueV();
        fT_ = sensor->GetValueT();
        float r = sensor->GetValueR();
        if (r > INIT_DATA_VALUE + 0.1 ) {
            fR_ = r;
        }
        if (fR_ > 0) {
            rRate_ = fabs((fR_ - fRBase_) * 100 / fRBase_);
        } else {
            rRate_ = ERROR_DATA_VALUE;
        }

        lastMeasureTime_ = sensor->GetLastMsTime();
        lastMeasureRTime_ = sensor->GetLastMsRTime();
    }
    return 0;
}

tuple<int, float, int, float> Battery::GetMeasureData() {
    return {lastMeasureTime_, fV_, lastMeasureRTime_, fR_};
}

int Battery::UpdateVAvg(float v) {
    vEquilibrium_ = fV_ - v;
    return 0;
}
int Battery::UpdateRAvg(float r) {
    rEquilibrium_ = fR_ - r;
    return 0;
}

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

int Battery::GetPort() {
    return port_;
}

int Battery::GetAddr() {
    return addr_;
}

}

