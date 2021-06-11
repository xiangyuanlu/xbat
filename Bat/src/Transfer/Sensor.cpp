#include <Transfer/Sensor.h>
#include <iostream>;

using namespace std;
namespace Xbat {
namespace Transfer {

Sensor::Sensor(int type, int port, int addr, int protocol):
        type_(type), port_(port), addr_(addr), protocol_(protocol){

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

}

void Sensor::MeasureGV() {

}

void Sensor::MeasureVandT() {
    cout<<"MeasureVandT addr:"<<addr_<<endl;
}

void Sensor::CaliV() {

}

void Sensor::CaliT() {

}

void Sensor::CaliR() {

}

void Sensor::ResetSensor() {

}


void Sensor::GetSensor() {

}


}
}
