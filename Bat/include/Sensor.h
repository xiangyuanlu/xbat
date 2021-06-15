#pragma once

#include <Transfer/Xbus.h>

using namespace Xbat::Transfer;
namespace Xbat {
class Sensor {
public:
    Sensor(int type, int addr, shared_ptr<Xbus> xbus);
    ~Sensor();

    void MeasureV();

    void MeasureT();

    void MeasureR();

    void MeasureI();

    void MeasureGV();

    void MeasureVandT();

    void CaliV();

    void CaliT();

    void CaliR();

    void ResetSensor();//恢复出厂设置

    int GetLastMsTime();

    float GetIValue();
    float GetVValue();

protected:
    shared_ptr<Request> req = nullptr;

private:
    int type_;//0:r, 1:i, 2:v
    int addr_;
    shared_ptr<Xbus> xbus_;
    int protocol_;

    float iValue_;
    float vValue_;
    int lastMeasureTime_;
};
}