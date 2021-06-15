#include <Group.h>
#include <Transfer/XbusManager.h>
#include <Transfer/XbusManager.h>
#include <spdlog/spdlog.h>
#include <UtilTime.h>

using namespace Xbat::Config;
using namespace Xbat::Util;
using namespace Xbat::Transfer;
using namespace std;
namespace Xbat {

Group::Group(int index) : groupIndex_(index) {
    auto &config = ConfigGroup::GetInstance();
    groupInfo_ = config.GetGroupInfo(index);
    groupParam_ = config.GetGroupParam(index);
    groupThreshold_ = config.GetGroupThreshold(index);

    collectTime_ = UtilTime::GetSystemTimeCount();
    //read and init battery(r sensor)
    int batNum = config.GetGroupBatNum(index);
//    SPDLOG_ERROR("group {0} init batNum{1}", index, batNum);
    for (int i = 0; i < batNum; i++) {
        auto data = config.GetGroupBattery(index, i);
        int port = std::get<0>(data);
        int addr = std::get<1>(data);
        if (port < 0 || port > XBAT_MAX_XBUS_NUM || addr <= 0 || addr > 255) {
            continue;
        }
        shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port);
//        std::cout<<"port:"<<port<<" addr:"<<addr<<std::endl;
        shared_ptr<Battery> bat = make_shared<Battery>(std::get<1>(data), std::get<2>(data), xbus);
        bat->Collection(true);
        battery_.push_back(bat);
    }

    //readd and init group i (i sensor)
    int iNum = config.GetGroupISensorNum(index);
//    SPDLOG_ERROR("group {0} init iNum{1}", index, iNum);
    for (int i = 0; i < iNum; i++) {
        auto data = config.GetGroupISensor(index, i);
        int port = std::get<0>(data);
        int addr = std::get<1>(data);
        if (port < 0 || port > XBAT_MAX_XBUS_NUM || addr <= 0 || addr > 10) {
            continue;
        }
        shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port);
        if (iSensors_.find(port) == iSensors_.end()) {
            vector<shared_ptr<Sensor>> vct;
            iSensors_[port] = vct;
        }
        iSensors_[port].push_back(make_shared<Sensor>(1, addr, xbus));
    }

    //readd and init group v (v sensor)
    int vNum = config.GetGroupVSensorNum(index);
//    SPDLOG_ERROR("group {0} init vNum{1}", index, vNum);
    for (int i = 0; i < vNum; i++) {
        auto data = config.GetGroupVSensor(index, i);
        int port = std::get<0>(data);
        int addr = std::get<1>(data);
        if (port < 0 || port > XBAT_MAX_XBUS_NUM || addr <= 0 || addr > 10) {
            continue;
        }
        shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port);
        if (vSensors_.find(port) == vSensors_.end()) {
            vector<shared_ptr<Sensor>> vct;
            vSensors_[port] = vct;
        }
        vSensors_[port].push_back(make_shared<Sensor>(2, addr, xbus));
    }

    //start thread
    thread trdWork(&Group::workLoop, this);
    trdWork.detach();

    thread calThread(&Group::GroupAverageCal, this);
    calThread.detach();
}

Group::~Group() {

}

json Group::GetInfo() {

}

void Group::Collection(bool enable) {
    if (enable) {
        map<int , shared_ptr<Xbus>> temp;
        for (auto& i : iSensors_) {
            temp[i.first] = XbusManager::GetInstance().GetXbus(i.first);
        }
        for (auto& i : vSensors_) {
            temp[i.first] = XbusManager::GetInstance().GetXbus(i.first);
        }

        for (auto& i : temp) {
            i.second->AddPeriod(std::dynamic_pointer_cast<Transaction>(shared_from_this()));
        }

    }
    collection_ = enable;
}


int Group::DO(int index) {
    for (auto& i : iSensors_) {
        if (i.first != index) {
            continue;
        }
        for (auto& j : i.second ) {
            if (j->GetLastMsTime() < collectTime_) {
                j->MeasureI();
            }
        }
    }

    for (auto& i : vSensors_) {
        if (i.first != index) {
            continue;
        }
        for (auto& j : i.second ) {
            if (j->GetLastMsTime() < collectTime_) {
                j->MeasureGV();
            }
        }
    }
}

void Group::GroupAverageCal() {
    while (collection_) {
        //TODO check i value is't init value
        int me_cycle = 0;
        float iValue;
        for (auto& i : iSensors_) {
            for (auto& j : i.second ) {//TODO 计算是否在同一轮采集中
                iValue += j->GetIValue();
            }
        }
        groupIValue_ = iValue;
        if (groupIValue_ >= groupParam_.charge_cur) {//chargeing
            me_cycle = groupParam_.charge_me_cycle;

        } else if (groupIValue_ < groupParam_.charge_cur && groupIValue_ > groupParam_.dis_charge_cur) {//full charge
            me_cycle = groupParam_.full_charge_me_cycle;

        } else {// discharge
            me_cycle = groupParam_.dis_charge_me_cycle;

        }
        if (UtilTime::GetSystemTimeCount() - collectTime_ >= me_cycle) {
            collectTime_ = UtilTime::GetSystemTimeCount();
        }
        std::this_thread::sleep_for(10ms);
    }

}

void Group::workLoop() {


}

}
