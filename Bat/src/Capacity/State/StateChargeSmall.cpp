#include "Capacity/State/StateChargeSmall.h"
#include "Capacity/CapacityCheck.h"
#include "G3000Manager.h"
#include "ConfigGroup.h"

namespace Xbat {
namespace Capacity {

CapCheckStates StateChargeSmall::Do(){
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    auto& dcm = DcManager::GetInstance();
    auto& g_cfgm = Config::ConfigGroup::GetInstance();
    GroupManager& grp_mgr = GroupManager::GetInstance();

    auto g_info = g_cfgm.GetGroupInfo(gno);
    float std_info_cap = g_info.std_cap;

        bool ret = dcm.QueryVoltageInCharge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 01");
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
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 02");
            return CapCheckStates::IDLE;
        }
        float v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("+++ after query charge out vol as v_bus:{0}", v_charge_out);

        auto group = grp_mgr.GetGroup(gno);
        if(nullptr == group){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 04");
            return CapCheckStates::IDLE;
        }
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max] = group->GetDataForCapCheck();
        //涓流充电
        float i_out_target = 0.01 * std_cap;


        SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
        ret = dcm.SetChargeCurrentOut(i_out_target);
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 05");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }

        SPDLOG_TRACE("+++ set charge out target vol:{0}", v_bus);
        ret = dcm.SetChargeVolOut(v_bus);
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 06");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        std::this_thread::sleep_for(2000ms);

    while(true){

        float dc_temp = 100.0f;
        bool ret = dcm.QueryTemp();
        if(false == ret){
            SPDLOG_INFO("+++ query temp no rsp");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL-> IDLE 00");
            return CapCheckStates::IDLE;
        }
        dc_temp = dcm.GetMaxTemp();
        SPDLOG_INFO("+++ after query temp:{}", dc_temp);

        if(dc_temp > 85){
            dcm.CloseChargeOut();
            std::this_thread::sleep_for(1000ms);
            continue;
        }else{
            dcm.OpenChargeOut();
        }

        ret = dcm.QueryVoltageInCharge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 01");
            return CapCheckStates::IDLE;
        }
        float v_bus = dcm.GetChargeVolIn();
        CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
        SPDLOG_TRACE("+++ after query charge in vol as v_bus:{0}", v_bus);

        i_out_target = 0.01 * std_cap;
        float current_ai = Tool::MeasureCurrentAi(gno);
        float i_diff = i_out_target - current_ai;
        i_out_target = i_out_target + i_diff;
        SPDLOG_TRACE("+++ set charge out target i:{0}  cap:{1}  ai:{2}", i_out_target, std_cap, current_ai);

        ret = dcm.SetChargeCurrentOut(i_out_target);
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 05");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        std::this_thread::sleep_for(2000ms);
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max] = group->GetDataForCapCheck();

        if(v_min > 11.1 || (v_min > 1.85 && v_min < 6)){
            SPDLOG_INFO("------------------------>  state switch to CHARGE_CONST_I");
            return CapCheckStates::CHARGE_CONST_I;
        }

    }

    SPDLOG_INFO("------------------------>  state switch to IDLE");
    ActionAfterFailure();
    return CapCheckStates::CHARGE_CONST_I;
}

CapCheckStates StateChargeSmall::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeSmall::GetState(){
    return CapCheckStates::IDLE;
}

void StateChargeSmall::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateChargeSmall::Clear(){
    // return CapCheckStates::IDLE;
}

void StateChargeSmall::Reset(){
    // return CapCheckStates::IDLE;
}

void StateChargeSmall::ActionAfterFailure(){
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    auto &dcm = DcManager::GetInstance();
    dcm.CloseChargeIn();
    dcm.CloseChargeOut();
}


}
}