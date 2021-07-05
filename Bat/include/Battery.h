#pragma once

#include <Transfer/Sensor.h>
#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

namespace Xbat {
class Battery : public Transfer::Transaction {
public:
    Battery(int port, int group, int addr, float fR);
    ~Battery();

    json GetInfo();
    void Start();
    void Stop();
    int GetPort();
    int GetAddr();

    int Invalidate() override;

    float GetValueV();
    float GetValueT();
    float GetValueR();

private:
    shared_ptr<Sensor> GetSensor();
private:
    int port_;
    int group_;
    int addr_;
    weak_ptr<Sensor> sensor_;
    float fV_;
    float fR_;
    float fT_;

    int lastMeasureTime_;
};
}


