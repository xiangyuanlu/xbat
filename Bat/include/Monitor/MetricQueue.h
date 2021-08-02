#pragma once

#include "Metric.h"
#include "Telemetry.h"

#include <condition_variable>
#include <list>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

using namespace std;
namespace Xbat {

class MetricQueue {
private:
    mutex mtxMetrics;
    condition_variable cvMetrics;
    list<shared_ptr<Metric>> lstMetrics;

    mutex mtxTelemetry;
    mutex mtxDelTelemetry;
    condition_variable cvTelemetry;
    condition_variable cvDelTelemetry;
    list<shared_ptr<Telemetry>> lstTelemetry;
    list<shared_ptr<Telemetry>> lstDelTelemetry;

public:
    int AddMetric(shared_ptr<Metric> m);
    int AddTelemetry(shared_ptr<Telemetry> m);
    int DelTelemetry(shared_ptr<Telemetry> m);
    vector<shared_ptr<Metric>> GetMetrics();
    vector<shared_ptr<Telemetry>> GetTelemetry();
    vector<shared_ptr<Telemetry>> GetDelTelemetry();
};
}