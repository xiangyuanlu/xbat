#pragma once

#include <Battery.h>
#include <ConfigGroup.h>

namespace Xbat {

class Group : public Transaction {
public:
    Group(int index);

    ~Group();

    json GetInfo();

    int UpdateGroup();

    void MeasureAllR();//手动测试
    void SetRparam();

    void SetMeasureParam();

    void SetThreshold();

    void ModGroup();//修改组

    void Collection(bool enable);

    void workLoop();
    void GroupAverageCal();

protected:
    int DO(int index) override;

//    vector<shared_ptr<Battery>> battery_;
    //info 字段
    //param 字段
    //阀值字段

private:
    bool collection_;
    int groupIndex_;
    int collectTime_;

    float groupIValue_;//TODO init value

    map<int, vector<std::shared_ptr<Sensor>>> iSensors_;//<port,sensor>
    map<int, vector<std::shared_ptr<Sensor>>> vSensors_;//<port,sensor>

    Xbat::Config::GroupInfo groupInfo_;
    Xbat::Config::GroupParam groupParam_;
    Xbat::Config::GroupThreshold groupThreshold_;

    std::vector<std::shared_ptr<Battery>> battery_;
};
//初始化全部内阻、电流、电压模块，
}