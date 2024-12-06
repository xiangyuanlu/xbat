#pragma once

#include <XbatDefine.h>

namespace Xbat {
namespace XNorth {
class North {
public:
    virtual int Start() = 0;

    virtual int Stop() = 0;

    virtual int GetLastNorthTime() = 0;

    virtual void CheckIPWhiteList() {};

    virtual bool GetConnectStatus() {return true;};
};
}
}