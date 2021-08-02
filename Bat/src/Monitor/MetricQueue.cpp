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

//  cvMetrics.notify_all();
    return 0;
}

int MetricQueue::AddTelemetry(shared_ptr<Telemetry> t) {
    std::unique_lock<mutex> lk(mtxTelemetry);
    if (lstTelemetry.size() > 102400) {
        lstTelemetry.pop_front();
        SPDLOG_ERROR("AddTelemetry size > 102400");
    }
    lstTelemetry.push_back(t);

//  cvTelemetry.notify_all();
    return 0;
}

int MetricQueue::DelTelemetry(shared_ptr<Telemetry> t) {
    std::unique_lock<mutex> lk(mtxDelTelemetry);
    if (lstDelTelemetry.size() > 1024) {
        lstDelTelemetry.pop_front();
    }
    lstDelTelemetry.push_back(t);

//    cvDelTelemetry.notify_all();
    return 0;
}

vector<shared_ptr<Metric>> MetricQueue::GetMetrics() {
    std::unique_lock<mutex> lk(mtxMetrics);
//  cvMetrics.wait_for(lk, 500ms, [this] { return lstMetrics.empty() == false; });

    std::vector<shared_ptr<Metric>> metrics;

    while (lstMetrics.empty() == false) {
        metrics.push_back(lstMetrics.front());
        lstMetrics.pop_front();
    }

    return metrics;
}

vector<shared_ptr<Telemetry>> MetricQueue::GetTelemetry() {
    std::unique_lock<mutex> lk(mtxTelemetry);
//  cvTelemetry.wait_for(lk, 200ms,
//                       [this] { return lstTelemetry.empty() == false; });

    std::vector<shared_ptr<Telemetry>> tele;

    while (lstTelemetry.empty() == false) {
        tele.push_back(lstTelemetry.front());
        lstTelemetry.pop_front();
    }

    return tele;
}

vector<shared_ptr<Telemetry>> MetricQueue::GetDelTelemetry() {
    std::unique_lock<mutex> lk(mtxDelTelemetry);
//    cvDelTelemetry.wait_for(lk, 200ms,
//                         [this] { return lstDelTelemetry.empty() == false; });

    std::vector<shared_ptr<Telemetry>> tele;

    while (lstDelTelemetry.empty() == false) {
        tele.push_back(lstDelTelemetry.front());
        lstDelTelemetry.pop_front();
    }

    return tele;
}

}