#pragma once

#include <string>
namespace Xbat {

class Metric {
    friend class Telemetry;

private:
    int group_;//组号
    int addr_;//电池号
    int index_;//测点序号
    char valType_; //0:int 1:float
    union val {
        int intVal;
        float floatVal;
    } val_;

    int state_ = 1;  //测点（0-通讯中断，1-正常，2-过高报警，3-不正常值，4-过低报警，5-错误数据，6-确认事件，7-未知，8-cep故障，30-停止采集）
    uint time_;

public:
    Metric(float val, int state);
    Metric(int val, int state);
    Metric(int state);

public:
    std::string ValueTxt();
    int ValueInt();
    float ValueFloat();
    int State();
    uint Time();
    std::string ID();
};
}