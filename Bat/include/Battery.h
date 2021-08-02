#pragma once

#include <Transfer/Sensor.h>
#include "Monitor/Telemetry.h"

#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

namespace Xbat {
class Battery : public Transfer::Transaction {
public:
    Battery(int port, int group, int addr, int batIndex, float fR, float fR_base);
    ~Battery();

    json GetInfo();
    void Start();
    void Stop();
    int GetPort();
    int GetAddr();

    int Invalidate() override;

    tuple<float, float, float, int, int, bool> GetMeasureData();
    tuple<float , float , float > GetCalData();
    tuple<float , int , int > GetRemainData();

    int UpdateVAvg(float v);
    int UpdateRAvg(float r);

    shared_ptr<Sensor> GetSensor();

private:
    void InitTelemetry();
    void AddTelemetry(int index, string name, string vtype, string unit, function<shared_ptr<Metric>()> getter);

private:
    int port_;
    int group_;
    int batIndex_;
    int addr_;
    weak_ptr<Sensor> sensor_;
    float vValue_;
    float rValue_;
    float tValue_;

    float fRBase_;
    float vEquilibrium_;
    float rEquilibrium_;
    float rRate_;
    float remainVolume_;
    int remainTime_;
    int soh_;

    int lastMeasureTime_;
    int lastMeasureRTime_;
    bool rValueUpdate_;

    std::map<std::string, shared_ptr<Telemetry>> mpTelemetry_;//北向测点

};
}


