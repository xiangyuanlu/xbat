#pragma once

#include <map>
#include <memory>
#include <mutex>
#include <vector>

#include "MetricQueue.h"
#include "Telemetry.h"
#include "Capacity/CapacityCheck.h"
#include "concurrentqueue.h"

namespace Xbat {

class MetricManager {
  friend class Telemetry;
  friend class Group;
  friend class Battery;
  friend class G3000Manager;
  friend class Capacity::CapacityCheck;

 private:
  MetricManager();
  ~MetricManager();
  MetricManager(const MetricManager&) = delete;
  MetricManager& operator=(const MetricManager&) = delete;

 private:
  std::mutex mtxMq_;
  weak_ptr<MetricQueue> mqArray_[16];

  std::unordered_map<string, shared_ptr<Telemetry>> mpTelemetry_;

  int AddMetric(shared_ptr<Metric> m);
  int AddTelemetry(shared_ptr<Telemetry> m);
  int DelTelemetry(shared_ptr<Telemetry> m);
  moodycamel::ConcurrentQueue<std::shared_ptr<Capacity::Event>> event_que_;

 public:
  static MetricManager& GetInstance();

  std::vector<shared_ptr<Telemetry>> GetAllTelemetry();
  shared_ptr<MetricQueue> AddMetricQueue();

  std::shared_ptr<Metric> GetMetric(const std::string& tid);

  int SetMetric(const std::string& tid, const std::string& args);
  void PushEvent( std::shared_ptr<Capacity::Event> evt);
  std::shared_ptr<Capacity::Event> PopEvent();

};
}  // namespace Xbat
