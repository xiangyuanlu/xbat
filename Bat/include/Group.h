#pragma once

#include <vector>
#include <Battery.h>
#include <ConfigGroup.h>
#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

using namespace Xbat::Transfer;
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

protected:
    int DO() override;

    int DO(std::shared_ptr<Response> resp) override;

//    vector<shared_ptr<Battery>> battery_;
    //info 字段
    //param 字段
    //阀值字段

private:
    Xbat::Config::GroupInfo groupInfo_;
    Xbat::Config::GroupParam groupParam_;
    Xbat::Config::GroupThreshold groupThreshold_;

    std::vector<std::shared_ptr<Battery>> battery_;
};
//初始化全部内阻、电流、电压模块，
}