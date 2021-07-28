#pragma once

#include <cinatra/nlohmann_json.hpp>

using json = nlohmann::json;
using namespace std;

namespace Xbat {

class NorthManager {
public:
    static NorthManager &GetInstance();

private:
    NorthManager();

    ~NorthManager();

    NorthManager(const NorthManager &) = delete;

    NorthManager &operator=(const NorthManager &) = delete;

public:
    json GetProtocolInfo();
    int SetProtocol(const json& js);
    json GetSleepConfig();
    int SetSleepConfig(int stauts, int time);
    int GetSleepStatus();

    int SetSnmp();
    int SetModbusTcp();
    int SetModbusRtu();
    int SetMqtt();


private:


};

}