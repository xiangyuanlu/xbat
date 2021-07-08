#pragma once

#include <Battery.h>
#include <ConfigGroup.h>
#include <list>
#include <tuple>

namespace Xbat {

class Group : public Transfer::Transaction {
public:
    Group(int index);

    ~Group();

    json GetInfo(bool detail = false);
    json GetParam();
    json GetThresholdJson();
    string GetThresholdString();

    json GetData();
    json GetDataDetail(int num, int size, int addr = 0);

    int GetBatNum();

    int SetParam(int r_cycle, int r_time);
    int SetParam(float c_cur, float dc_cur, int c_cycle, int fc_cycle, int dc_cycle, int try_cnt);

    int SetThreshold(Config::GroupThreshold &threshold);

    void Start();

    void Stop();

    bool ContainPort(int port);

    int UpdateGroup();

    void MeasureAllR();//手动测试

    void SetMeasureParam();

    void SetThreshold();

    void ModGroup();//修改组

    void workLoop();
    void GroupAverageCal();

    int GetCollectionTime();
    int GetRCollectionTime();

    int Invalidate() override;

private:
    bool groupRun_;
    int groupIndex_;
    int collectTime_;
    int collectRtime_;//手动采集内阻时间
    int collectRStatus_;//内阻状态（0-未测试，1-手动测试，2-自动测试）

    float groupIValue_;
    float groupVValue_;

    std::list<std::tuple<int ,int , std::weak_ptr<Sensor>>> sensors_;


    Xbat::Config::GroupInfo groupInfo_;
    Xbat::Config::GroupParam groupParam_;
    Xbat::Config::GroupThreshold groupThreshold_;

    std::vector<std::shared_ptr<Battery>> batterys_;
};
//初始化全部内阻、电流、电压模块，
}