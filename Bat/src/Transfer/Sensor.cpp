#include <Transfer/Sensor.h>
#include <Transfer/XbusManager.h>
#include <GroupManager.h>
#include <iostream>
#include <UtilTime.h>

using namespace std;
using namespace Xbat;
using namespace Xbat::Util;

namespace Xbat {
namespace Transfer {

Sensor::Sensor(int port, int addr) :
        port_(port), addr_(addr) {
    lastMeasureTime_ = 0;
    lastMeasureRTime_ = 0;
    group_ = -1;
    vValue_ = INIT_DATA_VALUE;
    rValue_ = INIT_DATA_VALUE;
    tValue_ = INIT_DATA_VALUE;
    iValue_ = INIT_DATA_VALUE;
    gvValue_ = INIT_DATA_VALUE;
}

Sensor::~Sensor() {

}

void Sensor::SetGroup(int group) {
    group_ = group;
}

int Sensor::GetPort() {
    return port_;
}

int Sensor::GetGroup() {
    return group_;
}

void Sensor::AddTrans(weak_ptr<Transaction> trans) {
    unique_lock<mutex> lk(lstMtx_);
    lstTrans_.push_back(trans);
}

shared_ptr<Xbus> Sensor::GetXbus() {
    auto xbus = xbus_.lock();
    if (xbus == nullptr) {
        xbus_ = XbusManager::GetInstance().GetXbus(port_);
        return xbus_.lock();
    }
    return xbus;
}

int Sensor::MeasureV(bool isAsync) {
    auto xbus =GetXbus();
    if (xbus == nullptr) {
        return ERROR_DATA_VALUE;
    }

    int cmd = 0x10;
    if (xbus->GetProtocol() == 4) {
        cmd = 0x17;
    }
    if (isAsync) {
        auto req = xbus->QueryAsync(addr_, cmd);
        if (req == nullptr) {
            return -1;
        }
        auto resp = req->Wait(500);
        if (resp == nullptr) {
            vValue_ = ERROR_DATA_VALUE;
            return -2;
        }
        vValue_ = resp->GetUint16(0);
    } else {
        auto resp = xbus->Query(addr_, cmd);
        if (resp != nullptr) {
            vValue_ = resp->GetUint16(0);
        } else {
            vValue_ = ERROR_DATA_VALUE;
            return -3;
        }
    }
    return 0;
}

int Sensor::MeasureT(bool isAsync) {
    return 0;
}

int Sensor::MeasureR(bool isAsync) {
    return 0;

}

int Sensor::MeasureI(bool isAsync) {
    cout << "MeasureI addr:" << addr_ << endl;
    return 0;

}

int Sensor::MeasureGV(bool isAsync) {
    cout << "MeasureGV addr:" << addr_ << endl;

    return 0;

}

int Sensor::MeasureVandT() {
    auto xbus =GetXbus();
    if (xbus == nullptr) {
        return ERROR_DATA_VALUE;
    }

    int protocol = xbus->GetProtocol();
    if (protocol < 2 || protocol == 4) {
        MeasureV();
        MeasureT();
    } else {
        auto resp = xbus->Query(addr_, 0x15);
        if (resp != nullptr) {
            vValue_ = resp->GetUint16(0);
            tValue_ = resp->GetUint16(1);
        } else {
            vValue_ = ERROR_DATA_VALUE;
            tValue_ = ERROR_DATA_VALUE;
        }
    }
    return 0;
}

int Sensor::CaliV() {
    return 0;

}

int Sensor::CaliT() {
    return 0;

}

int Sensor::CaliR() {
    return 0;

}

int Sensor::ResetSensor() {
    return 0;

}


int Sensor::GetLastMsTime() {
    return lastMeasureTime_;
}

float Sensor::GetValueV() {
    if (vValue_ <= ERROR_DATA_VALUE) {
        return vValue_;
    }
    auto xbus = GetXbus();
    if (xbus == nullptr) {
        return ERROR_DATA_VALUE;
    }
    if (xbus->GetProtocol() == 4) {//TODO V3.1
        return vValue_ * 0.001;
    }
    return vValue_ * 0.01;
}

float Sensor::GetValueT() {
    if (tValue_ <= ERROR_DATA_VALUE) {
        return tValue_;
    }
    return tValue_ * 0.1;
}

float Sensor::GetValueI() {
    if (iValue_ <= ERROR_DATA_VALUE) {
        return iValue_;
    }
    return iValue_;//TODO ---------------
}

float Sensor::GetValueR() {
    if (rValue_ <= ERROR_DATA_VALUE) {
        return rValue_;
    }
    return rValue_ * 0.02;//TODO ---------------
}

float Sensor::GetValueGV() {
    if (gvValue_ <= ERROR_DATA_VALUE) {
        return gvValue_;
    }
    return gvValue_;//TODO ---------------
}

int Sensor::DO() {
    bool updateData = false;
    //查找组
    GroupManager& groupMgr = GroupManager::GetInstance();
    auto group = groupMgr.GetGroup(group_);
    if (group == nullptr) {
        return 0;
    }

    if (lastMeasureTime_ < group->GetCollectionTime()) {
        if (addr_ > 0 && addr_ < 255) {
            MeasureVandT();
        } else if (addr_ < 0x9000) {
            MeasureI();
        } else {
            MeasureGV();
        }
        lastMeasureTime_ = UtilTime::GetSystemTimeCount();
        updateData = true;
    }

    if (addr_ > 0 && addr_ < 255) {
        if (lastMeasureRTime_ < group->GetRCollectionTime()) {
            MeasureR();
            lastMeasureRTime_ = UtilTime::GetSystemTimeCount();
            updateData = true;
        }
    }

    if (!updateData) {
        return 0;
    }

    //通知组和蓄电池更新数据
    unique_lock<mutex> lk(lstMtx_);
    if (lstTrans_.empty() == false) {
        auto tran = lstTrans_.front();
        lstTrans_.pop_front();

        if (auto stran = tran.lock()) {
            stran->Invalidate();
            lstTrans_.push_back(tran);
        }
    }
    return 0;
}
}
}
