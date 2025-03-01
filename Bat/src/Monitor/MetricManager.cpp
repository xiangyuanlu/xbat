#include <Monitor/MetricManager.h>

namespace Xbat {

MetricManager::MetricManager() {}
MetricManager::~MetricManager() {}
MetricManager& MetricManager::GetInstance() {
  static MetricManager mm;
  return mm;
}

int MetricManager::AddMetric(shared_ptr<Metric> m) {
  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray_[i].lock()) {
      q->AddMetric(m);
    }else{
      break;
    }
  }
  return 0;
}

int MetricManager::AddTelemetry(shared_ptr<Telemetry> t) {
  mpTelemetry_[t->ID()] = t;
  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray_[i].lock()) {
      q->AddTelemetry(t);
    }else{
      break;
    }
  }
  return 0;
}

int MetricManager::DelTelemetry(shared_ptr<Telemetry> t) {
  for (int i = 0; i < 16; i++) {
    if (auto q = mqArray_[i].lock()) {
      q->DelTelemetry(t);
    }else{
      break;
    }
  }
  if (mpTelemetry_.count(t->ID()) > 0) {
    mpTelemetry_.erase(t->ID());
  }
  return 0;
}

std::vector<shared_ptr<Telemetry>> MetricManager::GetAllTelemetry() {
  std::vector<shared_ptr<Telemetry>> vec;

  for (auto itm : mpTelemetry_) {
    vec.push_back(itm.second);
  }
  return vec;
}

shared_ptr<MetricQueue> MetricManager::AddMetricQueue() {
  std::unique_lock<std::mutex> lk(mtxMq_);
  for (int i = 0; i < 16; i++) {
    if (mqArray_[i].lock() == nullptr) {
      auto mq = make_shared<MetricQueue>();
      mqArray_[i] = mq;
      return mq;
    }
  }
  return nullptr;
}

std::shared_ptr<Metric> MetricManager::GetMetric(const std::string& tid) {
  try {
    return mpTelemetry_.at(tid)->GetterMetric();
  } catch (out_of_range& e) {
  } catch (exception& e) {
  }
  return nullptr;
}

int MetricManager::SetMetric(const std::string& tid, const std::string& args) {
  if (mpTelemetry_.count(tid) > 0) {
    return mpTelemetry_[tid]->Write(args);
  }
  return 1;
}


void MetricManager::PushEvent( std::shared_ptr<Capacity::Event> evt){
    event_que_.enqueue(evt);
}

std::shared_ptr<Capacity::Event> MetricManager::PopEvent(){
    std::shared_ptr<Capacity::Event> pev = nullptr;
    if (true == event_que_.try_dequeue(pev)){
      return pev;
    }else{
      return nullptr;
    }
}

}  // namespace Xbat
