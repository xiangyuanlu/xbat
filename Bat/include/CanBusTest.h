#pragma once

#include <queue>
#include <atomic>
#include <thread>

class CanBusTest{
public:
    static  CanBusTest& GetInstance();
    CanBusTest();
    ~CanBusTest();
    void Open();

private:
    CanBusTest(const CanBusTest &) = delete;
    CanBusTest &operator=(const CanBusTest &) = delete;


private:

    void SendLoop();
    std::atomic<bool> running=true;
  std::thread looper;
    std::queue<int> prio_low_;
    std::queue<int> prio_hig_;
};
