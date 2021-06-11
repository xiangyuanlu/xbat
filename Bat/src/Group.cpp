#include <Group.h>

using namespace Xbat::Config;
using namespace std;
namespace Xbat {

Group::Group(int index) {
    auto &config = ConfigGroup::GetInstance();
    groupInfo_ = config.GetGroupInfo(index);
    groupParam_ = config.GetGroupParam(index);
    groupThreshold_ = config.GetGroupThreshold(index);

    int batNum = config.GetGroupBatNum(index);

    for (int i = 0; i < batNum; i++) {
        auto data = config.GetGroupBattery(index, i);
        shared_ptr<Battery> bat = make_shared<Battery>(std::get<0>(data), std::get<1>(data), std::get<2>(data));
        battery_.push_back(bat);
    }

    //start thread

}

json Group::GetInfo() {

}
}
