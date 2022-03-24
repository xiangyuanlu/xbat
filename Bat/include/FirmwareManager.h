#pragma once

#include <list>
#include <tuple>
#include <vector>
#include <mutex>
#include <string>

using namespace std;

namespace Xbat {
class FirmwareManager {
private:
    FirmwareManager();

    ~FirmwareManager();

    FirmwareManager(const FirmwareManager &) = delete;

    FirmwareManager &operator=(const FirmwareManager &) = delete;

private:
    char buffer_[128 * 1024];
    char tmpBuffer_[256];
    int fileSize_ = 0;
    int version_ = 0;
    int fileCRC_ = 0;

    int frameNum_ = 0;
    char fileType_ = 0x01;

    int port_;//记录升级端口号
    int addr_ = -1;//记录升级地址
    int sensorType_ = 0;//记录升级模块类型
    mutex mutex_;
    list <std::tuple<int, int, int>> resultList_;
public:
    static FirmwareManager &GetInstance();

    int Reload(string content);

    int SetUpgradeSensor(int port, int addr, int type);

    tuple<int, int, int> GetUpgradeSensor();

    int GetVsersion();

    tuple<char *, int> GetBegin();

    tuple<char *, int> GetData(int index);

    tuple<char *, int> GetFinish();

    tuple<char *, int> GetActive();
};
}
