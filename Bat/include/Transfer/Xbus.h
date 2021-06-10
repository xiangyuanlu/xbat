#pragma once
#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

class Xbus {
public:
    json getInfo();


    void autoAddress();
    void setAddress();
    void clearAlarm();
    void setConfig();

//    vector<shared_ptr<Sensor>> sensors_;


//    std::shared_ptr<SerialPort> serialPort;
    //配置文件字段
};
