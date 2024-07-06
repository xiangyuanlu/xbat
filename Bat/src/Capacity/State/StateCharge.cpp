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

    bool ret = dcm.QueryVoltageInCharge();
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        ActionAfterFailure();
        SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 01");
        return CapCheckStates::IDLE;
    }
    float v_bus = dcm.GetChargeVolIn();
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    SPDLOG_TRACE("+++ after query charge in vol as v_bus:{0}", v_bus);

    //充电模块输出电压
    ret = dcm.QueryVoltageOutCharge();
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        ActionAfterFailure();
        SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 02");
        return CapCheckStates::IDLE;
    }

    float v_charge_out = dcm.GetChargeVolOut();
    SPDLOG_TRACE("+++ after query charge out vol:{0}", v_charge_out);

    if(v_charge_out > 56.8){
        SPDLOG_INFO("------------------------>  state switch to CHARGE_CONST_V");
        return CapCheckStates::CHARGE_CONST_V;
    }

    auto group = grp_mgr.GetGroup(gno);
    if(nullptr == group){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        ActionAfterFailure();
        SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 04");
        return CapCheckStates::IDLE;
    }
    auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max] = group->GetDataForCapCheck();
    //涓流充电
    if(v_min < 1.85 || (v_min > 6 && v_min < 11.1)){
        return CapCheckStates::CHARGE_SMALL;
        SPDLOG_INFO("------------------------>  state switch to CHARGE_SMALL");
    }else {
        return CapCheckStates::CHARGE_CONST_I;
        SPDLOG_INFO("------------------------>  state switch to CHARGE_CONST_I");
    }

    ActionAfterFailure();
    return CapCheckStates::IDLE;
}

CapCheckStates StateCharge::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateCharge::GetState(){
    return CapCheckStates::IDLE;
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

void StateCharge::ActionAfterFailure(){
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    auto &dcm = DcManager::GetInstance();
    dcm.CloseDischargeIn();
    dcm.CloseDischargeOut();
}


}
}