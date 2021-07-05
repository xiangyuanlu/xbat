#pragma once
#include <functional>
#include <Transfer/Xbus.h>

#define XBAT_MAX_XBUS_NUM 4  //从0开始

using namespace std;

namespace Xbat {
namespace Transfer {

class XbusManager {
public:
    static XbusManager &GetInstance();

    shared_ptr<Xbus> GetXbus(int id);

private:
    XbusManager();

    ~XbusManager();

    XbusManager(const XbusManager &) = delete;

    XbusManager &operator=(const XbusManager &) = delete;


    shared_ptr<Xbus> xbus_[XBAT_MAX_XBUS_NUM];
};
}
}

