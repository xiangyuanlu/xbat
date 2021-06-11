#pragma once

#include <mutex>
#include <list>
#include <vector>
#include <SerialPort.h>
#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

namespace Xbat {
namespace Transfer {
class Xbus {
public:
    Xbus(int index);

    ~Xbus();

    json GetInfo();

    int AutoAddress();

    void SetAddress();

    void ClearAlarm();

    void SetConfig();

    void GetRSensorList();

private:
    void recvLoop();

    void workLoop();

private:
    int m_rsNum;
    int m_isNum;
    int m_vsNum;
//    vector<shared_ptr<Sensor>> sensors_;

    vector<pthread_t> vcTrdHandle;//

    std::shared_ptr<XbatUtil::SerialPort> serialPort;
    //配置文件字段
};
}
}