#pragma once

#include <XbatDefine.h>
#include <thread>

namespace Xbat {
namespace XNorth {
class North {
public:
    virtual int Start() = 0;

    virtual int Stop() = 0;

    virtual std::chrono::time_point<std::chrono::steady_clock> GetLastNorthTime() = 0;

    virtual void CheckIPWhiteList() {};

};
}
}