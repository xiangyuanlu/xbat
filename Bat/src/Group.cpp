#include <Group.h>
#include <Transfer/XbusManager.h>
#include <spdlog/spdlog.h>
#include <UtilTime.h>
#include <UtilString.h>

using namespace Xbat::Config;
using namespace Xbat::Util;
using namespace Xbat::Transfer;
using namespace std;
namespace Xbat {

Group::Group(int index) : groupIndex_(index) {
    groupIValue_ = ERROR_DATA_VALUE;
    groupVValue_ = ERROR_DATA_VALUE;
    chargeStatus_ = 2;
    groupRun_ = true;
    collectRtime_ = 0;
    collectRStatus_ = 0;

    auto &config = ConfigGroup::GetInstance();
    groupInfo_ = config.GetGroupInfo(index);
    groupParam_ = config.GetGroupParam(index);
    groupThreshold_ = config.GetGroupThreshold(index);

    collectTime_ = UtilTime::GetSystemTimeCount();

    int batNum = config.GetGroupBatNum(index);
//    SPDLOG_ERROR("group {0} init batNum{1}", index, batNum);
    for (int i = 0; i < batNum; i++) {
        auto data = config.GetGroupBattery(index, i);
        int port = std::get<0>(data);
        int addr = std::get<1>(data);
        if (port < 0 || port > XBAT_MAX_XBUS_NUM || addr <= 0 || addr > 255) {
            continue;
        }
        shared_ptr<Battery> bat = make_shared<Battery>(port, index, addr, i+1, std::get<2>(data), groupInfo_.ir_bm);
        batterys_.push_back(bat);
    }

    auto addFun = [&] (int port, int addr) {
        if (port < 0 || port > XBAT_MAX_XBUS_NUM) {
            return;
        }
        weak_ptr<Sensor> s;
        sensors_.push_back({port, addr, s});
    };

    //readd and init group i (i sensor)
    int iNum = config.GetGroupISensorNum(index);
    for (int i = 0; i < iNum; i++) {
        auto data = config.GetGroupISensor(index, i);
        addFun(std::get<0>(data), std::get<1>(data) + 0x8000);
    }

    //readd and init group v (v sensor)
    int vNum = config.GetGroupVSensorNum(index);
    for (int i = 0; i < vNum; i++) {
        auto data = config.GetGroupVSensor(index, i);
        addFun(std::get<0>(data), std::get<1>(data) + 0x9000);
    }

    //start thread
    thread trdWork(&Group::workLoop, this);
    trdWork.detach();

    thread calThread(&Group::GroupAverageCal, this);
    calThread.detach();
}

Group::~Group() {

}

json Group::GetInfo(bool detail) {
    json js;
    js["group"] = groupIndex_;
    js["brand"] = groupInfo_.brand;
    js["model"] = groupInfo_.model;
    js["v_std"] = UtilString::FloatToString(groupInfo_.std_vol, 0);
    js["v_std_fc"] = UtilString::FloatToString(groupInfo_.std_fc_vol, 3);
    js["vol_std"] = UtilString::FloatToString(groupInfo_.std_cap, 0);
    js["i_range"] = UtilString::FloatToString(groupInfo_.cur_range, 1);
    js["v_range"] = UtilString::FloatToString(groupInfo_.vol_range, 1);
    js["r_base"] = UtilString::FloatToString(groupInfo_.ir_bm, 3);

    int iCount = 0;
    int vCount = 0;
    string xbus[XBAT_MAX_XBUS_NUM] = {"", "", "", ""};
    string i_index = "";
    string v_index = "";
    for (auto& item : sensors_) {
        int port = std::get<0>(item);
        int addr = std::get<1>(item);
        if (addr > 0x9000) {
            vCount++;
            js["v_port_index"] =  port;

            if (v_index != "") v_index += ",";
            v_index += to_string(addr - 0x9000);
        } else {
            iCount++;
            js["i_port_index"] =  port;

            if (i_index != "") i_index += ",";
            i_index += to_string(addr - 0x8000);
        }
        if (port >= 0 && port < XBAT_MAX_XBUS_NUM) {
            xbus[port] = "XBUS" + to_string(port+1);
        }
    }
    js["r_count"] = batterys_.size();
    js["i_count"] = iCount;
    js["v_count"] = vCount;
    if (iCount == 0) {
        json nul;
        js["i_port_index"] = 0;
        js["i_index"] = nul;
    } else {
        js["i_index"] = i_index;
    }

    if (vCount == 0) {
        json nul;
        js["v_port_index"] = 0;
        js["v_index"] = nul;
    } else {
        js["v_index"] = v_index;
        json nul;
        js["test"] = nul;
    }

    int rNum[XBAT_MAX_XBUS_NUM] = {0, 0, 0, 0};
    int rStartIndex[XBAT_MAX_XBUS_NUM] = {255, 255, 255, 255};
    for (auto bat : batterys_) {
        int port = bat->GetPort();
        int addr = bat->GetAddr();
        if (port >= 0 && port < XBAT_MAX_XBUS_NUM) {
            xbus[port] = "XBUS" + to_string(port+1);
            rNum[port]++;
            rStartIndex[port] = addr < rStartIndex[port] ? addr : rStartIndex[port];
        }
    }

    if (detail) {
        int combineType = 0;
        json portList = json::array();
        for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
            if (xbus[i].size() > 0) {
                combineType |= 0x01 << i;
            }
            if (rNum[i] > 0) {
                json pJs;
                pJs["port"] = i;
                pJs["size"] = rNum[i];
                pJs["start_addr"] = rStartIndex[i];
                portList.push_back(pJs);
            }
        }
        js["port_list"] = portList;
        js["port_combine_type"] = combineType;
    } else {
        string typeStr = "";
        for (auto& s : xbus) {
            if (s.size() > 0) {
                if (typeStr.size()) {
                    typeStr += "+";
                }
                typeStr += s;
            }
        }
        js["port_combine_type"] = typeStr;
    }

    if (groupInfo_.load_cur > 0.001) {
        js["i_load"] = groupInfo_.load_cur;
        js["soc_file"] = "group.xlsx";
    }

    return js;
}

json Group::GetParam() {
    json js;
    js["group"] = groupIndex_;
    js["plan_period"] = groupParam_.r_cycle;
    js["plan_time"] = groupParam_.r_time;
    js["pre_day"] = groupParam_.r_last_time;
    js["next_day"] = groupParam_.r_next_time;
    js["status"] = collectRStatus_;//内阻采集状态

    js["condition_for_charge"] = groupParam_.c_cur;
    js["condition_for_disCharge"] = groupParam_.dc_cur;
    js["period_on_charge"] = groupParam_.c_cycle;
    js["period_on_disCharge"] = groupParam_.dc_cycle;
    js["period_on_fullCharge"] = groupParam_.fc_cycle;
    js["retry_count"] = groupParam_.try_cnt;
    return js;
}

json Group::GetThresholdJson() {
    json js;
    js["group"] = groupIndex_;
    if (groupThreshold_.max_vol >= 0) {
        js["group_v_max"] = UtilString::FloatToString(groupThreshold_.max_vol, 3);
        js["group_v_min"] = UtilString::FloatToString(groupThreshold_.min_vol, 3);
        js["v_fc_max"] = UtilString::FloatToString(groupThreshold_.max_fc_vol, 3);
        js["v_fc_min"] = UtilString::FloatToString(groupThreshold_.min_fc_vol, 3);
        js["v_charge_max"] = UtilString::FloatToString(groupThreshold_.max_c_vol, 3);
        js["v_discharge_min"] = UtilString::FloatToString(groupThreshold_.min_dc_vol, 3);
        js["v_equilibrium_max"] = UtilString::FloatToString(groupThreshold_.max_equ_vol, 3);
        js["t_max"] = UtilString::FloatToString(groupThreshold_.max_temp, 1);
        js["t_min"] = UtilString::FloatToString(groupThreshold_.min_temp, 1);
        js["i_charge_max"] = UtilString::FloatToString(groupThreshold_.max_c_cur, 1);
        js["i_discharge_max"] = UtilString::FloatToString(groupThreshold_.max_dc_cur, 1);
        js["r_change_max"] = UtilString::FloatToString(groupThreshold_.max_rc_ir, 1);
        js["r_equilibrium_max"] = UtilString::FloatToString(groupThreshold_.max_equ_ir, 2);
    } else {
        json nul;
        js["group_v_max"] = nul;
        js["group_v_min"] = nul;
        js["v_fc_max"] = nul;
        js["v_fc_min"] = nul;
        js["v_charge_max"] = nul;
        js["v_discharge_min"] = nul;
        js["v_equilibrium_max"] = nul;
        js["t_max"] = nul;
        js["t_min"] = nul;
        js["i_charge_max"] = nul;
        js["i_discharge_max"] = nul;
        js["r_change_max"] = nul;
        js["r_equilibrium_max"] = nul;
    }
    return js;

}

string Group::GetThresholdString() {
    string content = to_string(groupIndex_ + 1) + ",";
    if (groupThreshold_.max_vol >= 0) {
        content += UtilString::FloatToString(groupThreshold_.max_vol, 3) + ",";
        content += UtilString::FloatToString(groupThreshold_.min_vol, 3) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_fc_vol, 3) + ",";
        content += UtilString::FloatToString(groupThreshold_.min_fc_vol, 3) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_c_vol, 3) + ",";
        content += UtilString::FloatToString(groupThreshold_.min_dc_vol, 3) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_equ_vol, 3) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_temp, 1) + ",";
        content += UtilString::FloatToString(groupThreshold_.min_temp, 1) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_c_cur, 1) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_dc_cur, 1) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_rc_ir, 1) + ",";
        content += UtilString::FloatToString(groupThreshold_.max_equ_ir, 2) + "\n";
    } else {
        content += ",,,,,,,,,,,,\n";
    }
    return content;
}

json Group::GetData() {
    json js;
    json nl;
    js["group"] = groupIndex_;
    js["count"] = batterys_.size();
    if (groupIValue_ > ERROR_DATA_VALUE+1) {
        js["i_group"] = groupIValue_;
    } else {
        js["i_group"] = nl;
    }
    if (groupVValue_ > ERROR_DATA_VALUE+1) {
        js["v_group"] = groupVValue_;
    } else {
        js["v_group"] = nl;
    }
    js["charge_status"] = chargeStatus_;
    js["remain_volume"] = "--";
    js["remain_discharge_time"] = "--";
    return js;
}

json Group::GetDataDetail(int num, int size, int addr) {
    json jsData;
    json jsList = json::array();
    int total = batterys_.size();
    jsData["total"] = total;

    if (addr != 0) {
        if (addr > 0 && addr <= total) {
            jsList.push_back(batterys_[addr-1]->GetInfo());
        }
        jsData["list"] = jsList;
        return jsData;
    }

    int i = 0, start = 0;
    start = (num - 1) * size;
    for (auto &sensor : batterys_) {
        if (sensor) {
            i++;
            if (i > start) {
                if (jsList.size() >= size) {
                    break;
                }
                jsList.push_back(sensor->GetInfo());
            }
        }
    }
    jsData["list"] = jsList;
    return jsData;
}

int Group::GetBatNum() {
    return batterys_.size();
}

int Group::SetParam(int r_cycle, int r_time) {
    groupParam_.r_cycle = r_cycle;
    groupParam_.r_time = r_time;
    if (r_cycle == 0) {
        groupParam_.r_next_time = 0;
    } else {
        groupParam_.r_next_time = UtilTime::GetTodayMorningCount() + groupParam_.r_cycle * 24 * 60 * 60 + r_time;
    }

    auto& configGroup = Config::ConfigGroup::GetInstance();
    configGroup.SetGroupParam(groupIndex_, groupParam_);
    configGroup.FileChange();
    configGroup.Save();
    return 0;
}

int Group::SetParam(float c_cur, float dc_cur, int c_cycle, int fc_cycle, int dc_cycle, int try_cnt) {
    groupParam_.c_cur = c_cur;
    groupParam_.dc_cur = dc_cur;
    groupParam_.fc_cycle = fc_cycle;
    groupParam_.dc_cycle = dc_cycle;
    groupParam_.try_cnt = try_cnt;
    auto& configGroup = Config::ConfigGroup::GetInstance();
    configGroup.SetGroupParam(groupIndex_, groupParam_);
    configGroup.FileChange();
    configGroup.Save();
    return 0;
}


int Group::SetThreshold(Config::GroupThreshold &threshold) {
    groupThreshold_ = threshold;
    auto& configGroup = Config::ConfigGroup::GetInstance();
    configGroup.SetGroupThreshold(groupIndex_, threshold);
    return 0;
}

shared_ptr<Sensor> Group::GetSensor(int port, int addr) {
    shared_ptr<Sensor> sensor;
    shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port);
    if (xbus) {
        sensor = xbus->GetSensor(addr);
        if (sensor) {
            sensor->AddTrans(groupIndex_, std::dynamic_pointer_cast<Transaction>(shared_from_this()));
            //设置量程
            float range = groupInfo_.cur_range;
            if (addr > 0x9000) {
                range = groupInfo_.vol_range;
            }
            sensor->SetSensorRange(range);
        }

    }
    return sensor;
}

void Group::Start() {
    for (auto& item : sensors_) {
        auto s = std::get<2>(item).lock();
        if (!s) {
            int port = std::get<0>(item);
            int addr = std::get<1>(item);
            std::get<2>(item) = GetSensor(port, addr);
        }
    }

    for (auto bat : batterys_) {
        bat->Start();
    }
}

void Group::Stop() {
    groupRun_ = false;

    for (auto bat : batterys_) {
        bat->Stop();
    }
}

bool Group::ContainPort(int port) {
    for (auto& item : sensors_) {
        int p = std::get<0>(item);
        if (p == port) return true;
    }

    for (auto bat : batterys_) {
        if (bat->GetPort() == port) return true;
    }
    return false;
}

int Group::Invalidate() {
    return 0;
}

void Group::InvalidateAll() {
    Invalidate();
    for (auto bat : batterys_) {
        bat->Invalidate();
    }
}
void Group::MeasureAllR() {
    collectRtime_ = UtilTime::GetSystemTimeCount();
}

void Group::GroupAverageCal() {
    std::this_thread::sleep_for(1000ms);

    bool isCalAvg = false;
    while (groupRun_) {
        float iMsValue = INIT_DATA_VALUE;
        float vMsValue = INIT_DATA_VALUE;
        for (auto& i : sensors_) {
            int port = std::get<0>(i);
            int addr = std::get<1>(i);
            auto sensor = std::get<2>(i).lock();
            if (!sensor) {
                sensor = GetSensor(port, addr);
                std::get<2>(i) = sensor;
            }
            if (sensor) {
                if (addr < 0x9000) {
                    float v = sensor->GetValueI();
                    if (v <= ERROR_DATA_VALUE + 1) {
                    } else {
                        if (iMsValue <= ERROR_DATA_VALUE + 1) {
                            iMsValue = v;
                        } else {
                            iMsValue += v;
                        }
                    }
                } else {
                    float v = sensor->GetValueGV();//TODO 根据不同返回值判断模块不同告警
                    if (v <= ERROR_DATA_VALUE + 1) {
                    } else {
                        if (vMsValue <= ERROR_DATA_VALUE + 1) {
                            vMsValue = v;
                        } else {
                            vMsValue += v;
                        }
                    }
                }
            }
        }
        groupIValue_ = iMsValue;
        if (vMsValue > 0) {
            groupVValue_ = vMsValue;
        }

        //计算均衡度：
        // 方法一：计算是否在同一轮采集中 如果全部模块的采集时间都大于当前采集时间点，认为是属于一轮采集已经完成
        // 如一部分大于，另一部分小于，则判断小于的部分与当前时间点的差值，小于阀值则认为可以计算（暂定阀值10s）
        // 方法二：当采集时间点变更时，触发一次计算
        //方法三：先计算采集时间都大于当前采集时间点的模块，当采集时间点变更时，触发一次全部模块计算
        float vSumValue = 0;
        float rSumValue = 0;
        list<shared_ptr<Battery>> vList;
        list<shared_ptr<Battery>> rList;
        for (auto bat : batterys_) {
            if (bat == nullptr) {
                continue;
            }
            auto data = bat->GetMeasureData();
            int vTime = std::get<0>(data);
            float v = std::get<1>(data);
            int rTime = std::get<2>(data);
            float r = std::get<3>(data);
            if (v > ERROR_DATA_VALUE+1) {
                if (isCalAvg) {//不管采集时间，直接使用计算
                    vSumValue += v;
                    vList.push_back(bat);
                } else if (vTime >= collectTime_) {//根据实际采集时间，大于采集点的值，才使用计算
                    vSumValue += v;
                    vList.push_back(bat);
                }
            }

            if (r > ERROR_DATA_VALUE+1) {
                if (rTime >= GetRCollectionTime()) {
                    rSumValue += v;
                    rList.push_back(bat);
                }
            }
        }

        if (vMsValue < 0) {
            groupVValue_ = vSumValue;
        }

        isCalAvg = false;
        if (!vList.empty()) {
            float vAvg = vSumValue / vList.size();
            for (auto bat : vList) {
                bat->UpdateVAvg(vAvg);
            }
        }

        if (!rList.empty()) {
            float rAvg = rSumValue / rList.size();
            for (auto bat : rList) {
                bat->UpdateRAvg(rAvg);
            }
        }

        //计算下一次采集时间，根据不同状态
        int cycle = 0;
        if (groupIValue_ >= groupParam_.c_cur) {//chargeing
            cycle = groupParam_.c_cycle;
            chargeStatus_ = 0;
        } else if ((groupIValue_ < groupParam_.c_cur && groupIValue_ > groupParam_.dc_cur) ||
                groupIValue_ < ERROR_DATA_VALUE + 1) {//full charge
            cycle = groupParam_.fc_cycle;
            chargeStatus_ = 2;
        } else {// discharge
            chargeStatus_ = 1;
            cycle = groupParam_.dc_cycle;

        }
        if (UtilTime::GetSystemTimeCount() - collectTime_ >= cycle) {
            collectTime_ = UtilTime::GetSystemTimeCount();
            isCalAvg = true;
        }
        std::this_thread::sleep_for(10ms);

        if (UtilTime::GetSystemTimeCount() >  groupParam_.r_next_time && groupParam_.r_next_time > 0) {
            groupParam_.r_last_time = groupParam_.r_next_time;
            groupParam_.r_next_time = groupParam_.r_last_time + groupParam_.r_cycle * 24 * 60 * 60;
            auto& config = ConfigGroup::GetInstance();
            config.SetGroupParam(groupIndex_, groupParam_);
            config.FileChange();
            config.Save();
        }
    }
}

void Group::workLoop() {


}

int Group::GetCollectionTime() {
    return collectTime_;
}

int Group::GetRCollectionTime() {
    int time = collectRtime_ > groupParam_.r_last_time ? collectRtime_ : groupParam_.r_last_time;
    return time;
}

}
