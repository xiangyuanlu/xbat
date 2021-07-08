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
        shared_ptr<Battery> bat = make_shared<Battery>(port, index, addr, i+1, std::get<2>(data));
        batterys_.push_back(bat);
    }

    auto addFun = [&] (int port, int addr) {
        if (port < 0 || port > XBAT_MAX_XBUS_NUM) {
            return;
        }
        shared_ptr<Xbus> xbus = XbusManager::GetInstance().GetXbus(port);
        auto s = xbus->GetSensor(addr);
        if (s != nullptr) s->SetGroup(index);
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
    js["v_std"] = groupInfo_.std_vol;
    js["v_std_fc"] = groupInfo_.std_fc_vol;
    js["vol_std"] = groupInfo_.std_cap;
    js["i_range"] = groupInfo_.cur_range;
    js["v_range"] = groupInfo_.vol_range;
    js["r_base"] = groupInfo_.ir_bm;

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
        json portList;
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
    js["status"] = collectRStatus_;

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
    js["group"] = groupIndex_;
    js["count"] = batterys_.size();
    js["v_group"] = 0;
    js["i_group"] = 0;
    js["charge_status"] = 2;
    js["remain_volume"] = "--";
    js["remain_discharge_time"] = "--";
    return js;
}

json Group::GetDataDetail(int num, int size, int addr) {
    json jsData;
    json jsList;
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
    auto& configGroup = Config::ConfigGroup::GetInstance();
    configGroup.SetGroupParam(groupIndex_, groupParam_);
    configGroup.FileChange();
    configGroup.Save();
    //TODO 更新本地采集时间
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

void Group::Start() {
    groupRun_ = false;
    for (auto& item : sensors_) {
        auto s = std::get<2>(item).lock();
        if (s != nullptr) s->AddTrans(std::dynamic_pointer_cast<Transaction>(shared_from_this()));
    }

    for (auto bat : batterys_) {
        bat->Start();
    }
}

void Group::Stop() {
    groupRun_ = false;
    for (auto& item : sensors_) {
        auto s = std::get<2>(item).lock();
        if (s != nullptr) s->SetGroup(-1);
    }

    for (auto bat : batterys_) {
        bat->Stop();
    }
}

bool Group::ContainPort(int port) {
    for (auto& item : sensors_) {
        auto s = std::get<2>(item).lock();
        if (s != nullptr && s->GetPort() == port) return true;
    }

    for (auto bat : batterys_) {
        if (bat->GetPort() == port) return true;
    }
    return false;
}

int Group::Invalidate() {
    return 0;
}

void Group::MeasureAllR() {
    collectRtime_ = UtilTime::GetSystemTimeCount();
    while (groupRun_) {

    }
    collectRtime_ = 0;
}

void Group::GroupAverageCal() {
    bool isCalAvg = false;

    while (groupRun_) {
        //TODO check i value is't init value
        int cycle = 0;
        float iValue = INIT_DATA_VALUE;
        for (auto& i : sensors_) {
//            for (auto& j : i.second ) {
                //TODO 计算是否在同一轮采集中 如果全部模块的采集时间都大于当前采集时间点，认为是属于一轮采集已经完成
                //TODO 如一部分大于，另一部分小于，则判断小于的部分与当前时间点的差值，小于阀值则认为可以计算（暂定阀值10s）
                //TODO 另一种方法：当采集时间点变更时，触发一次计算
                //iValue += j->GetIValue();
//            }
        }
        if (iValue > ERROR_DATA_VALUE) {
            groupIValue_ = iValue;
        }

        //计算下一次采集时间，根据不同状态
        if (groupIValue_ >= groupParam_.c_cur) {//chargeing
            cycle = groupParam_.c_cycle;

        } else if ((groupIValue_ < groupParam_.c_cur && groupIValue_ > groupParam_.dc_cur) ||
                groupIValue_ < ERROR_DATA_VALUE + 1) {//full charge
            cycle = groupParam_.fc_cycle;
        } else {// discharge
            cycle = groupParam_.dc_cycle;

        }
        if (UtilTime::GetSystemTimeCount() - collectTime_ >= cycle) {
            collectTime_ = UtilTime::GetSystemTimeCount();
        }
        std::this_thread::sleep_for(10ms);
    }

}

void Group::workLoop() {


}

int Group::GetCollectionTime() {
    return collectTime_;
}

int Group::GetRCollectionTime() {
    if (collectRtime_ > 0) return collectRtime_;
    return groupParam_.r_next_time;
}

}
