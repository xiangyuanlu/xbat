#pragma once

#include <North.h>
#include <map>
#include <thread>
#include <mutex>

using namespace std;

namespace Xbat {
namespace XNorth {

class NorthManager {
public:
    static NorthManager &GetInstance();

private:
    NorthManager();

    ~NorthManager();

    NorthManager(const NorthManager &) = delete;

    NorthManager &operator=(const NorthManager &) = delete;

    int StopNorth(string name);

public:
    int SetSleepConfig(int status, int time);
    int GetSleepStatus();
    int SetSleepStatus(int status);

    int StartNorth(string name);

    void CheckNorthSleep();

    void CheckIPWhiteList();
private:
    bool allProtocolEnable_ = false;

    //加锁
    mutex mtxNorth_;
    map<std::string, shared_ptr<North>> mpNorth_;

    int sleepConfig_;//是否休眠  0：关闭休眠功能  1：打开休眠功能
    int checkIntervalTime_;//配置休眠时间，当超过该时间没有北向读取时，进行休眠操作
    int sleepStatus_;//当前休眠状态 0:唤醒 1:休眠
    int lastSetSleepTime_;//记录上次设置休眠状态时间，用来计算失败时下一次设置时间
};
}
}