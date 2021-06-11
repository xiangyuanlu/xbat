#pragma once
#include <Transfer/Request.h>
#include <Transfer/Response.h>

namespace Xbat {
namespace Transfer {
class Sensor {
    friend class Xbus;
public:
    Sensor(int type, int port, int addr, int protocol);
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


    void GetSensor();//get data

protected:
    shared_ptr<Request> req = nullptr;

private:
    int type_;
    int port_;
    int addr_;
    int protocol_;
    int group_;
};
}
}