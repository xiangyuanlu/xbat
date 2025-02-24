#include "Capacity/State/StateCharge.h"
#include "Capacity/CapacityCheck.h"
#include "G3000Manager.h"
#include "ConfigGroup.h"

namespace Xbat {
namespace Capacity {

CapCheckStates StateCharge::Do(){
    std::this_thread::sleep_for(1000ms);

    int gno = CapacityCheck::GetInstance().GetGroupNo();
    auto& dcm = DcManager::GetInstance();
    GroupManager& grp_mgr = GroupManager::GetInstance();
    G3000Manager& g3000_mgr = G3000Manager::GetInstance();
    SPDLOG_INFO("--------------------------------start charge wait---");

    Config::IoBody do2{"DO2_OUT",0};
    vector<Config::IoBody> dos{do2};
    Config::ConfigGpio::GetInstance().Set(dos);
    SPDLOG_INFO("+++ set DO2_OUT to 0");

    // CapacityCheck::GetInstance().GetCheckInfo().k2_k3_status = "闭合";
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_WAIT_CHARGE;
    CapacityCheck::GetInstance().Invalidate(0);

    SPDLOG_INFO("+++ close discharge out");
    bool ret = dcm.CloseDischargeOut();
    if(false == ret ||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------> CAP_CHARGE -> CHARGE_SMALL close discharge out return false");
        return ActionAfterFailure();
    }

    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr == group){
        SPDLOG_ERROR("------------> CAP_CHARGE -> CHARGE_SMALL group get nullptr");
        return ActionAfterFailure();
    }
    float v_bat_min = FLOAT_MAX;
    auto gparam = group->GetGroupParam();
    //等待温度
    while(true) {
        auto [t1_v, t2_v, relay_sts] = g3000_mgr.GetEnvData();
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min,r_max] = group->GetDataForCapCheck();
        float t_env = (t1_v + t2_v) / 2;
        v_bat_min = v_min;
        if(t_max > t_env + 5 ){
            SPDLOG_TRACE("charge wait because temp t1_env:{0}  t2_env:{1}  t_max:{2}", t1_v, t2_v, t_max);
            std::this_thread::sleep_for(1000ms);
            continue;
        }else{
            SPDLOG_INFO("CHARGE_WAIT to CHARGE temp t1_env:{0}  t2_env:{1}  t_max:{2}", t1_v, t2_v, t_max);
            break;
        }

        float current_ai = Tool::MeasureCurrentAi(gno);
        float i_3 = group->GetGroupILoad();
        SPDLOG_TRACE(" +++ i_3:{0}  ai:{1}  param_dc:{2}", i_3, current_ai, gparam.dc_cur);

        if((current_ai < gparam.dc_cur) && (fabs( current_ai) >= fabs(i_3))){
            SPDLOG_ERROR("------------------> charge wait -> IDLE power loss ai:{0} > i3:{1}", current_ai, i_3);
            Config::IoBody do1{"DO1_OUT",0};
            vector<Config::IoBody> dos{do1};
            Config::ConfigGpio::GetInstance().Set(dos);
            SPDLOG_INFO("+++ set DO1_OUT to 0");
            return CapCheckStates::IDLE;
        }
    }

    float current_ai = Tool::MeasureCurrentAi(gno);
    float i_3 = group->GetGroupILoad();
    SPDLOG_TRACE(" +++ i_3:{0}  ai:{1}  param_dc:{2}", i_3, current_ai, gparam.dc_cur);

    if((current_ai < gparam.dc_cur) && (fabs( current_ai) >= fabs(i_3))){
        SPDLOG_ERROR("------------------> charge wait -> IDLE power loss ai:{0} > i3:{1}", current_ai, i_3);
        Config::IoBody do1{"DO1_OUT",0};
        vector<Config::IoBody> dos{do1};
        Config::ConfigGpio::GetInstance().Set(dos);
        SPDLOG_INFO("+++ set DO1_OUT to 0");
        return CapCheckStates::IDLE;
    }

    ret = dcm.QueryVoltageInCharge();
    if(false == ret ||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        SPDLOG_ERROR("------------> CAP_CHARGE -> CHARGE_SMALL query charge in vol return false");
        return ActionAfterFailure();
    }
    float v_bus = dcm.GetChargeVolIn();
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    //todo invalidate
    SPDLOG_TRACE("+++ after query charge in vol as v_bus:{0}", v_bus);
    std::this_thread::sleep_for(100ms);


    ret = dcm.QueryVoltageOutCharge();
    if(false == ret ||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        SPDLOG_ERROR("------------> CAP_CHARGE -> CHARGE_SMALL query charge out vol return false");
        return ActionAfterFailure();
    }
    float v_charge_out = dcm.GetChargeVolOut();
    //todo invalidate
    SPDLOG_TRACE("+++ after query charge out vol as v_bus:{0}", v_charge_out);
    CapacityCheck::GetInstance().Invalidate(0);

    std::this_thread::sleep_for(100ms);

    //涓流充电
    if(v_bat_min < 1.85 || (v_bat_min > 6 && v_bat_min < 11.1)){
        return CapCheckStates::CHARGE_SMALL;
        SPDLOG_INFO("------------------------>  state switch to CHARGE_SMALL");
    }else {
        return CapCheckStates::CHARGE_CONST_I;
        SPDLOG_INFO("------------------------>  state switch to CHARGE_CONST_I");
    }

    return ActionAfterFailure();
}

CapCheckStates StateCharge::Abort(uint8_t type){
    abort_ = type;
    return CapCheckStates::CHARGE_SMALL;
}

CapCheckStates StateCharge::GetState(){
    return CapCheckStates::CAP_CHARGE;
}

void StateCharge::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateCharge::Clear(){
    // return CapCheckStates::IDLE;
}

void StateCharge::Reset(){
    // return CapCheckStates::IDLE;
}

CapCheckStates StateCharge::ActionAfterFailure(){
    // CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
    // Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    // std::this_thread::sleep_for(5ms);
    // Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
    // SPDLOG_INFO("+++ set DO1_OUT to 0");
    // std::this_thread::sleep_for(5ms);
    // Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    // auto &dcm = DcManager::GetInstance();
    // dcm.CloseDischargeIn();
    // dcm.CloseDischargeOut();
    return CapCheckStates::CHARGE_SMALL;
}

CapCheckStates StateCharge::AbortAction(){
    abort_ = 0;
    return CapCheckStates::CHARGE_SMALL;
}

void StateCharge::SetGroupNo(int gno){
;
}

}
}