#pragma once

#include <North.h>
#include <map>
#include <thread>
#include <mutex>
#include <memory>

using namespace std;

namespace Xbat {
namespace XNorth {

enum NorthSleepConfig {
    Sleep_Disable,
    Sleep_Enable
};

enum NorthSleepStatus {
    S_Status_Normal,//南向采集正常
    S_Status_Sleep //南向采集休眠
};

class NorthManager {
public:
    static NorthManager &GetInstance();
    bool GetConnectStatus();

private:
    NorthManager();

    ~NorthManager();

    NorthManager(const NorthManager &) = delete;

    NorthManager &operator=(const NorthManager &) = delete;

    int StopNorth(string name);
public:
    int SetSleepConfig(int status, int time);
    int GetSleepStatus();

    int StartNorth(string name);

    void CheckNorthSleep();

    void CheckIPWhiteList();

    void SetLastNorthTime();
private:
    bool allProtocolEnable_ = false;

    //加锁
    mutex mtxNorth_;
//    mutex mtxConfig_;
    map<std::string, shared_ptr<North>> mpNorth_;

    NorthSleepConfig sleepConfig_;//是否休眠  0：关闭休眠功能  1：打开休眠功能
    uint32_t checkIntervalTime_;//配置休眠时间，当超过该时间没有北向读取时，进行休眠操作
    NorthSleepStatus sleepStatus_;//当前休眠状态 0:唤醒 1:休眠
    uint32_t lastSetSleepTime_;//记录上次设置休眠状态时间，用来计算失败时下一次设置时间
    uint32_t lastNorthTime_ = 0;//上一次北向请求时间
};
}
}