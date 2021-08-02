#include <Battery.h>
#include <Transfer/XbusManager.h>
#include <UtilString.h>
#include <Monitor/MetricManager.h>

using namespace Xbat::Transfer;
namespace Xbat {

Battery::Battery(int port, int group, int addr, int batIndex, float fR, float fR_base):
        port_(port), group_(group), addr_(addr), batIndex_(batIndex), fRBase_(fR_base) {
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
}

Battery::~Battery() {

}

json Battery::GetInfo() {
    json js;
    json nul;

    auto checkFloatData = [&](const string keyStr, float value, int bit) {
        if (value <= ERROR_DATA_VALUE+1) {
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
        vValue_ = sensor->GetValueV();
        tValue_ = sensor->GetValueT();
        lastMeasureTime_ = sensor->GetLastMsTime();

        float r = sensor->GetValueR();
        if (r > INIT_DATA_VALUE + 0.1 ) {//内阻为非初始值
            rValue_ = r;
        }
        if (rValue_ > 0) {
            rRate_ = fabs((rValue_ - fRBase_) * 100 / fRBase_);
        } else {
            rRate_ = ERROR_DATA_VALUE;
        }

        if (lastMeasureRTime_ > 0 && lastMeasureRTime_ < sensor->GetLastMsRTime()) {
            rValueUpdate_ = true;
        }
        lastMeasureRTime_ = sensor->GetLastMsRTime();
    }

    for (auto tele : mpTelemetry_) {
        auto m = tele.second->GetterMetric();
        if (m != nullptr) {
            MetricManager::GetInstance().AddMetric(m);
        }
    }
    return 0;
}

tuple<float, float, float, int, int, bool> Battery::GetMeasureData() {
    if (vValue_ <= ERROR_DATA_VALUE+0.1 && tValue_ <= ERROR_DATA_VALUE+0.1) {
        GetSensor();
    }
    bool rUpdate = rValueUpdate_;
    if (rValueUpdate_) {
        rValueUpdate_ = false;
    }
    return {vValue_, tValue_, rValue_, lastMeasureTime_, lastMeasureRTime_, rUpdate};
}

tuple<float , float , float > Battery::GetCalData() {
    return {vEquilibrium_, rEquilibrium_, rRate_};
}

tuple<float , int , int > Battery::GetRemainData() {
    return {remainVolume_, remainTime_, soh_};

}

int Battery::UpdateVAvg(float v) {
    vEquilibrium_ = vValue_ - v;
    return 0;
}
int Battery::UpdateRAvg(float r) {
    rEquilibrium_ = rValue_ - r;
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

void Battery::InitTelemetry() {
    AddTelemetry(1, to_string(addr_) + "电压", "float", "V", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(vValue_, 1); });
    AddTelemetry(2, to_string(addr_) + "内阻", "float", "mhm", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(rValue_, 1); });
    AddTelemetry(3, to_string(addr_) + "温度", "float", "℃", [&]() -> shared_ptr<Metric> { return make_shared<Metric>(tValue_, 1); });
}

void Battery::AddTelemetry(int index, string name, string vtype, string unit, function<shared_ptr<Metric>()> getter) {

    auto telem = std::make_shared<Telemetry>(group_+1, addr_, index, name, vtype, unit, getter);
    string id = to_string(group_+1) + "_0_" + to_string(index);
    mpTelemetry_[id] = telem;
    MetricManager::GetInstance().AddTelemetry(telem);
}

}

