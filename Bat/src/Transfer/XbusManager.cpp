#include <Transfer/XbusManager.h>
#include <spdlog/spdlog.h>

namespace Xbat {
namespace Transfer {

XbusManager::XbusManager() {
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        xbus_[i] = make_shared<Xbus>(i);
    }

}

XbusManager::~XbusManager() {}

XbusManager &XbusManager::GetInstance() {
    static XbusManager mng;
    return mng;
}

shared_ptr<Xbus> XbusManager::GetXbus(int id) {
    if (id >= 0 && id < XBAT_MAX_XBUS_NUM) {
        return xbus_[id];
    }
    return nullptr;
}

}
}
