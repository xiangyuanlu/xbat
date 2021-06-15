#include <Sensor.h>
#include <iostream>;

using namespace std;
namespace Xbat {

Sensor::Sensor(int type, int addr, shared_ptr<Xbus> xbus):
        type_(type), addr_(addr), xbus_(xbus){
    lastMeasureTime_ = 0;
    protocol_ = xbus_->GetProtocol();
}

Sensor::~Sensor() {

}

void Sensor::MeasureV() {

}

void Sensor::MeasureT() {

}

void Sensor::MeasureR() {

}

void Sensor::MeasureI() {
    cout<<"MeasureI addr:"<<addr_<<endl;

}

void Sensor::MeasureGV() {
    cout<<"MeasureGV addr:"<<addr_<<endl;

}

void Sensor::MeasureVandT() {
    cout<<"MeasureVandT addr:"<<addr_<<endl;
    if (protocol_ < 2) {
        MeasureV();
        MeasureT();
    } else {
        xbus_->Query(addr_, 0x15);
    }
}

void Sensor::CaliV() {

}

void Sensor::CaliT() {

}

void Sensor::CaliR() {

}

void Sensor::ResetSensor() {

}


int Sensor::GetLastMsTime() {
    return lastMeasureTime_;
}

float Sensor::GetIValue() {
    return iValue_;
}

float Sensor::GetVValue() {
    return vValue_;
}
}
