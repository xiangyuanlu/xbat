#include <Battery.h>
#include <Transfer/XbusManager.h>
#include <UtilString.h>

using namespace Xbat::Transfer;
namespace Xbat {

Battery::Battery(int port, int group, int addr, int batIndex, int fR, float fR_base):
        port_(port), group_(group), addr_(addr), batIndex_(batIndex), rValue_(fR), fRBase_(fR_base) {
    vValue_ = INIT_DATA_VALUE;
    tValue_ = INIT_DATA_VALUE;
    rValue_ = rValue_ > 0 ? rValue_ : INIT_DATA_VALUE;

    vEquilibrium_ = INIT_DATA_VALUE;
    rEquilibrium_ = INIT_DATA_VALUE;
    rRate_ = INIT_DATA_VALUE;

    remainVolume_ = INIT_DATA_VALUE;
    remainTime_ = INIT_DATA_VALUE;
    soh_ = INIT_DATA_VALUE;

    lastMeasureTime_ = 0;
}

Battery::~Battery() {

}

json Battery::GetInfo() {
    json js;
    json nul;

    auto checkIntData = [&](const string keyStr, int value, int bit) {
        if (value <= ERROR_DATA_VALUE+1) {
            js[keyStr] = nul;
        } else {
            js[keyStr] = Util::UtilString::IntToFString(value, bit);
        }
    };

    auto checkFloatData = [&](const string keyStr, float value, int bit) {
        if (value <= ERROR_DATA_VALUE+1) {
            js[keyStr] = nul;
        } else {
            js[keyStr] = Util::UtilString::FloatToString(value, bit);
        }
    };

    js["group"] = group_;
    js["bat_index"] = batIndex_;
    checkIntData("voltage", vValue_, 3);
    checkIntData("temperature", tValue_, 1);
    checkIntData("r", rValue_, 2);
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
        float r = sensor->GetValueR();
        if (r > ERROR_DATA_VALUE + 0.1 ) {//内阻为非初始值
            rValue_ = r;
        }
        if (rValue_ > 0) {
            rRate_ = fabs((rValue_*0.01 - fRBase_) * 100 / fRBase_);
        } else {
            rRate_ = ERROR_DATA_VALUE;
        }

        lastMeasureTime_ = sensor->GetLastMsTime();
        lastMeasureRTime_ = sensor->GetLastMsRTime();
    }
    return 0;
}

tuple<int, int, int, int, int> Battery::GetMeasureData() {
    if (vValue_ <= ERROR_DATA_VALUE && tValue_ <= ERROR_DATA_VALUE) {
        GetSensor();
    }

    return {vValue_, tValue_, rValue_, lastMeasureTime_, lastMeasureRTime_};
}

tuple<float , float , float > Battery::GetCalData() {
    return {vEquilibrium_, rEquilibrium_, rRate_};
}

tuple<float , int , int > Battery::GetRemainData() {
    return {remainVolume_, remainTime_, soh_};

}

int Battery::UpdateVAvg(float v) {
    vEquilibrium_ = vValue_*0.001 - v;
    return 0;
}
int Battery::UpdateRAvg(float r) {
    rEquilibrium_ = rValue_*0.01 - r;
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

