//
// Created by wuzhixi on 2021/6/2.
//

#ifndef XBAT_V3_1_GROUP_H
#define XBAT_V3_1_GROUP_H

class Group {
    void measureAllR();//手动测试
    void setRparam();
    void setMeasureParam();
    void setThreshold();
    void modGroup();//修改组


    vector<shared_ptr<Sensor>> sensors_;
    //info 字段
    //param 字段
    //阀值字段

};
//初始化全部内阻、电流、电压模块，
#endif //XBAT_V3_1_GROUP_H
