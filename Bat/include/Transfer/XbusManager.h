#pragma once;
#include <functional>

#include <Transfer/Xbus.h>
#include <cinatra/nlohmann_json.hpp>

#define XBAT_MAX_XBUS_NUM 4  //从0开始

using json = nlohmann::json;
using namespace std;

namespace Xbat {
namespace Transfer {

class XbusManager {
public:
    static XbusManager &GetInstance();

private:
    XbusManager();

    ~XbusManager();

    XbusManager(const XbusManager &) = delete;

    XbusManager &operator=(const XbusManager &) = delete;

public:


    shared_ptr<Xbus> GetXbus(int id);

    shared_ptr<Xbus> xbus_[XBAT_MAX_XBUS_NUM];
};
}
}

