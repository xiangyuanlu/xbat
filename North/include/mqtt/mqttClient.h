#pragma once
#include <string.h>
#include <mutex>
#include <North.h>
#include <mosquittopp.h>
#include <vector>
#include <thread>
#include <Monitor/MetricManager.h>
#include <atomic>

namespace Xbat {
namespace XNorth {

class MqttClient : public North, public mosqpp::mosquittopp {
public:
    MqttClient(std::string cid, std::string host, int port, std::string name);

    ~MqttClient();

    int Start();

    int Stop();

    int GetLastNorthTime();

    void CheckIPWhiteList();
    bool GetConnectStatus();
protected:
    void on_connect(int rc) override;
    void on_disconnect(int rc) override;
    void on_publish(int mid) override;
    void on_subscribe(int, int /*qos_count*/,
                      const int* /*granted_qos*/) override;
    void on_message(const struct mosquitto_message* /*message*/) override;

private:
    void MetricPublish();
    void EventPublish();

    void Monitor();

private:
    bool running_ = true;
    std::thread trdMonitor_;

    // support multi IP in a north
    int hostIndex_ = 0;
    std::vector<std::string> hosts_;
    int port_;
    std::string name_;
    std::string sn_;

    int midReg_;
    pthread_t tHandle_;
    std::shared_ptr<MetricQueue> mq_;

    std::string topicReg_;
    std::string topicPush_;
    std::string topicResource_;
    std::string topicSetMetric_;
    std::string topicGetTele_;
    std::string topGetTeleResp_;
    std::string topSetMetricResp_;
    std::string topicCapacitySetMetric_;
    std::string topicCapacitySetMetricResp_;
    std::string topicPubEvent_;

    int midSetMetric_;

    std::string password_;
    bool regOK_ = false;
    std::atomic<bool> connectStatus_ = false;
    std::string token_;

    char buffer_[512 * 1024];
    char event_buffer_[512 * 1024];

    bool sendAllTele_;
    int lastNorthTime_;
    std::vector<std::thread> threads_;
};

}
}