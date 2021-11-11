#include <Monitor/MetricQueue.h>
#include <spdlog/spdlog.h>

#include <iostream>
#include <thread>
namespace Xbat {

int MetricQueue::AddMetric(shared_ptr<Metric> m) {
    std::unique_lock<mutex> lk(mtxMetrics);
    if (lstMetrics.size() > 102400) {
        lstMetrics.pop_front();
        SPDLOG_ERROR("AddMetric size > 102400");
    }
    lstMetrics.push_back(m);
    return 0;
}

int MetricQueue::AddTelemetry(shared_ptr<Telemetry> t) {
    std::unique_lock<mutex> lk(mtxTelemetry);
    if (lstTelemetry.size() > 102400) {
        lstTelemetry.pop_front();
        SPDLOG_ERROR("AddTelemetry size > 102400");
    }
    lstTelemetry.push_back(t);
    return 0;
}

int MetricQueue::DelTelemetry(shared_ptr<Telemetry> t) {
    std::unique_lock<mutex> lk(mtxTelemetry);
    if (lstTelemetry.size() > 102400) {
        lstTelemetry.pop_front();
    }
    t->SetDel();
    lstTelemetry.push_back(t);
    return 0;
}

vector<shared_ptr<Metric>> MetricQueue::GetMetrics() {
    std::unique_lock<mutex> lk(mtxMetrics);
    std::vector<shared_ptr<Metric>> metrics;
    while (lstMetrics.empty() == false) {
        metrics.push_back(lstMetrics.front());
        lstMetrics.pop_front();
    }
    return metrics;
}

vector<shared_ptr<Telemetry>> MetricQueue::GetTelemetry() {
    std::unique_lock<mutex> lk(mtxTelemetry);
    std::vector<shared_ptr<Telemetry>> tele;

    while (lstTelemetry.empty() == false) {
        tele.push_back(lstTelemetry.front());
        lstTelemetry.pop_front();
    }
    return tele;
}

}