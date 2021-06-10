//
// Created by wuzhixi on 2021/6/2.
//

#ifndef XBAT_V3_1_XBUS_H
#define XBAT_V3_1_XBUS_H

class SerialPort;
class Xbus {
    void autoAddress();
    void setAddress();
    void clearAlarm();
    void setConfig();

    void getStatus();//...
    vector<shared_ptr<Sensor>> sensors_;


    std::shared_ptr<SerialPort> serialPort;
    //配置文件字段
};
#endif //XBAT_V3_1_XBUS_H
