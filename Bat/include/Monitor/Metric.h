#pragma once

#include <string>
namespace Xbat {

class Metric {
    friend class Telemetry;

private:
    std::string id_;
    std::string strVal;

    char valType_; //0:int 1:float 2:string
    union val {
        int intVal;
        float floatVal;
    } val_;

    int state_ = 1;  //测点（0-通讯中断，1-正常，2-过高报警，3-不正常值，4-过低报警，5-错误数据，6-确认事件，7-未知，8-cep故障，30-停止采集）
    long time_;

public:
    Metric(float val, int state);
    Metric(int val, int state);
    Metric(int state);
    Metric(std::string val, int state);

public:
    std::string ValueTxt();
    int ValueInt();
    float ValueFloat();
    std::string ValueStr();

    int State();
    uint Time();
    std::string ID();
};
}