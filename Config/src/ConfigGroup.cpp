#include <ConfigGroup.h>

namespace Xbat {
namespace Config {

ConfigGroup::ConfigGroup() {
    PeelFile("group.toml");
    fullPath_ = CurrentDir() + "/Config/group.toml";
    tableToml_ = toml::parse_file(fullPath_);
}

ConfigGroup::~ConfigGroup() {}

ConfigGroup &ConfigGroup::GetInstance() {
    static ConfigGroup cfgGroup;
    return cfgGroup;
}

GroupInfo ConfigGroup::GetGroupInfo(int index) {
    GroupInfo groupInfo;
    groupInfo.brand = tableToml_["bat_group"][index]["info"]["brand"].value_or("");
    groupInfo.model = tableToml_["bat_group"][index]["info"]["model"].value_or("");
    groupInfo.std_vol = tableToml_["bat_group"][index]["info"]["std_vol"].value_or(0.0f);
    groupInfo.std_fc_vol = tableToml_["bat_group"][index]["info"]["std_fc_vol"].value_or(0.0f);
    groupInfo.std_cap = tableToml_["bat_group"][index]["info"]["std_cap"].value_or(0.0f);
    groupInfo.cur_range = tableToml_["bat_group"][index]["info"]["cur_range"].value_or(0.0f);
    groupInfo.vol_range = tableToml_["bat_group"][index]["info"]["vol_range"].value_or(0.0f);
    groupInfo.ir_bm = tableToml_["bat_group"][index]["info"]["ir_bm"].value_or(0.0f);
    groupInfo.load_cur = tableToml_["bat_group"][index]["info"]["load_cur"].value_or(0.0f);

    return groupInfo;
}

GroupParam ConfigGroup::GetGroupParam(int index) {
    GroupParam groupParam;
    groupParam.r_cycle = tableToml_["bat_group"][index]["param"]["ir_cycle"].value_or(30);
    groupParam.r_day_time = tableToml_["bat_group"][index]["param"]["ir_time"].value_or(82800);
    groupParam.r_last_time = tableToml_["bat_group"][index]["param"]["ir_last_time"].value_or(0);
    groupParam.r_next_time = tableToml_["bat_group"][index]["param"]["ir_next_time"].value_or(0);
    groupParam.charge_cur = tableToml_["bat_group"][index]["param"]["c_cur"].value_or(5);
    groupParam.dis_charge_cur = tableToml_["bat_group"][index]["param"]["dc_cur"].value_or(-5);
    groupParam.charge_me_cycle = tableToml_["bat_group"][index]["param"]["c_cycle"].value_or(60);
    groupParam.full_charge_me_cycle = tableToml_["bat_group"][index]["param"]["fc_cycle"].value_or(60);
    groupParam.dis_charge_me_cycle = tableToml_["bat_group"][index]["param"]["dc_cycle"].value_or(3);
    groupParam.try_cnt = tableToml_["bat_group"][index]["param"]["try_cnt"].value_or(2);
    return groupParam;
}

GroupThreshold ConfigGroup::GetGroupThreshold(int index) {
    GroupThreshold groupThreshold;
    groupThreshold.max_vol = tableToml_["bat_group"][index]["threshold"]["max_vol"].value_or(0.0f);
    groupThreshold.min_vol = tableToml_["bat_group"][index]["threshold"]["min_vol"].value_or(0.0f);
    groupThreshold.max_fc_vol = tableToml_["bat_group"][index]["threshold"]["max_fc_vol"].value_or(0.0f);
    groupThreshold.min_fc_vol = tableToml_["bat_group"][index]["threshold"]["min_fc_vol"].value_or(0.0f);
    groupThreshold.max_c_vol = tableToml_["bat_group"][index]["threshold"]["max_c_vol"].value_or(0.0f);
    groupThreshold.min_dc_vol = tableToml_["bat_group"][index]["threshold"]["min_dc_vol"].value_or(0.0f);
    groupThreshold.max_equ_vol = tableToml_["bat_group"][index]["threshold"]["max_equ_vol"].value_or(0.0f);
    groupThreshold.max_temp = tableToml_["bat_group"][index]["threshold"]["max_temp"].value_or(0.0f);
    groupThreshold.min_temp = tableToml_["bat_group"][index]["threshold"]["min_temp"].value_or(0.0f);
    groupThreshold.max_c_cur = tableToml_["bat_group"][index]["threshold"]["max_c_cur"].value_or(0.0f);
    groupThreshold.max_dc_cur = tableToml_["bat_group"][index]["threshold"]["max_dc_cur"].value_or(0.0f);
    groupThreshold.max_rc_ir = tableToml_["bat_group"][index]["threshold"]["max_rc_ir"].value_or(0.0f);
    groupThreshold.max_equ_ir = tableToml_["bat_group"][index]["threshold"]["max_equ_ir"].value_or(0.0f);
    return groupThreshold;
}

int ConfigGroup::SetGroupInfo(int index, GroupInfo *data) {
    return 0;
}

int ConfigGroup::SetGroupParam(int index, GroupParam *data) {
    return 0;

}

int ConfigGroup::SetGroupThreshold(int index, GroupThreshold *data) {
    return 0;

}

int ConfigGroup::UpdateGroupBattery(int index) {
    return 0;

}

int ConfigGroup::AddGroup(int index) {
    return 0;

}

int ConfigGroup::DelGroup(int index) {
    return 0;

}

int ConfigGroup::GetGroupIndex(int index) {
    return tableToml_["bat_group"][index]["id"].value_or(-1);
}

int ConfigGroup::GetGroupBatNum(int group) {
    auto arr =  tableToml_["bat_group"][group]["battery"].as_array();
    if (arr != nullptr) {
        return tableToml_["bat_group"][group]["battery"].as_array()->size();
    }
    return 0;
}

tuple<int, int, float > ConfigGroup::GetGroupBattery(int group, int index) {
    int port = tableToml_["bat_group"][group]["battery"][index]["port"].value_or(-1);
    int addr = tableToml_["bat_group"][group]["battery"][index]["addr"].value_or(-1);
    float r_value = tableToml_["bat_group"][group]["battery"][index]["r_value"].value_or(0.0f);
    return {port , addr, r_value};
}

int ConfigGroup::GetGroupISensorNum(int group) {
    auto arr =  tableToml_["bat_group"][group]["groupISensor"].as_array();
    if (arr != nullptr) {
        return tableToml_["bat_group"][group]["groupISensor"].as_array()->size();
    }
    return 0;
}

tuple<int, int> ConfigGroup::GetGroupISensor(int group, int index) {
    int port = tableToml_["bat_group"][group]["groupISensor"][index]["port"].value_or(-1);
    int addr = tableToml_["bat_group"][group]["groupISensor"][index]["addr"].value_or(-1);
    return {port , addr};
}

int ConfigGroup::GetGroupVSensorNum(int group) {
    auto arr =  tableToml_["bat_group"][group]["groupVSensor"].as_array();
    if (arr != nullptr) {
        return tableToml_["bat_group"][group]["groupVSensor"].as_array()->size();
    }
    return 0;
}

tuple<int, int> ConfigGroup::GetGroupVSensor(int group, int index) {
    int port = tableToml_["bat_group"][group]["groupVSensor"][index]["port"].value_or(-1);
    int addr = tableToml_["bat_group"][group]["groupVSensor"][index]["addr"].value_or(-1);
    return {port , addr};
}

}
}