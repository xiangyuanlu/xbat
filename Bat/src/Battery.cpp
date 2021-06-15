#include <Battery.h>
#include <GroupManager.h>

namespace Xbat {

Battery::Battery(int addr, float fR, shared_ptr<Xbus> xbus):
        addr_(addr), fR_(fR), xbus_(xbus) {
    std::cout<<"Battery init"<<std::endl;
    sensor_ = make_shared<Sensor>(0, addr, xbus);
    fV_ = 0;
    fT_ = 0;
    port_ = xbus_->GetIndex();
}

Battery::~Battery() {

}

void Battery::Collection(bool enable) {
    if (enable) {
        xbus_->AddPeriod(std::dynamic_pointer_cast<Transaction>(shared_from_this()));
    }
    collection_ = enable;
}

int Battery::DO(int index) {

    //组记录更新需要采集的时间点，比如15：30：00 需要采集，线程更新这个时间
    //模块记录采集时间，如果采集时间大于组的时间，认为已经采集过了。如果当前采集时间比组时间小，则需要采集，然后更新当前采集时间
    //向组询问是否采集


    sensor_->MeasureVandT();
    //如何解决校准或测试时，同步更新电池的数据和时间？外部调用接口更新 Y

    //自动采集？调用传感器接口进行采集 Y
    return 0;
}
}

