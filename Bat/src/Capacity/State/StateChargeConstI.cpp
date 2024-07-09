#include "Capacity/State/StateChargeConstI.h"
#include "Capacity/CapacityCheck.h"
#include "G3000Manager.h"
#include "ConfigGroup.h"
#include <fstream>
namespace Xbat {
namespace Capacity {

// static void DebugStep(){
//     while(true){
//         std::fstream fs;
//         int step = 0;
//         fs.open("/xbrother/data/debug", std::ios::out | std::ios::out | std::ios::app);
//         fs >> step;
//         if(0 == step){
//             std::this_thread::sleep_for(1000ms);
//             continue;
//         }else{
//             fs << 0;
//             fs.close();
//             break;
//         }
//         fs.close(); 
//     }
// }

CapCheckStates StateChargeConstI::Do(){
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
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I -> IDLE 01");
            return CapCheckStates::IDLE;
        }
        float v_bus = dcm.GetChargeVolIn();
        CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
        CapacityCheck::GetInstance().Invalidate(0);

        SPDLOG_TRACE("+++ after query charge in vol as v_bus:{0}", v_bus);
DebugStep();
        //充电模块输出电压
        ret = dcm.QueryVoltageOutCharge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I -> IDLE 02");
            return CapCheckStates::IDLE;
        }
        float v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("+++ after query charge out vol as v_bus:{0}", v_charge_out);


        auto group = grp_mgr.GetGroup(gno);
        if(nullptr == group){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I -> IDLE 03");
            return CapCheckStates::IDLE;
        }
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max] = group->GetDataForCapCheck();
        //涓流充电
        float i_out_target = 0.2 * std_cap;
DebugStep();

        SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
        ret = dcm.SetChargeCurrentOut(i_out_target);
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I -> IDLE 04");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
DebugStep();

        SPDLOG_TRACE("+++ set charge out target vol:{0}", 54);
        ret = dcm.SetChargeVolOut(54);
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I -> IDLE 05");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
DebugStep();

        dcm.OpenChargeIn();
        dcm.OpenChargeOut();

    std::this_thread::sleep_for(20000ms);

    while(true){
DebugStep();

        float dc_temp = 100.0f;
        bool ret = dcm.QueryTemp();
        if(false == ret){
            SPDLOG_INFO("+++ query temp no rsp");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I-> IDLE 06");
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
        std::this_thread::sleep_for(3000ms);
DebugStep();

        ret = dcm.QueryVoltageInCharge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I -> IDLE 07");
            return CapCheckStates::IDLE;
        }
        v_bus = dcm.GetChargeVolIn();
        CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
        CapacityCheck::GetInstance().Invalidate(0);
        SPDLOG_TRACE("+++ after query charge in vol as v_bus:{0}", v_bus);
DebugStep();

        ret = dcm.QueryChargeCurrentOut();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 08");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }

        float i_charge_out = dcm.GetChargeCurrentOut();
        SPDLOG_TRACE("+++ after query charge out i:{0}", i_charge_out);

        if(i_charge_out > 0.2 * std_cap * 1.2){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 09");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }

        float current_ai = Tool::MeasureCurrentAi(gno);
DebugStep();

        ret = dcm.QueryVoltageOutCharge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_I -> IDLE 10");
            return CapCheckStates::IDLE;
        }
        v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("+++ after query charge out vol as v_bus:{0}", v_charge_out);

        if(v_charge_out >= 54 && current_ai < 0.02 * std_cap){
            SPDLOG_INFO("------------------------>  state switch to IDLE 11 v_charge_out:{0} ai:{1}", v_charge_out, current_ai);
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
    }

    SPDLOG_INFO("------------------------>  state switch to IDLE 12");
    ActionAfterFailure();
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeConstI::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeConstI::GetState(){
    return CapCheckStates::IDLE;
}

void StateChargeConstI::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateChargeConstI::Clear(){
    // return CapCheckStates::IDLE;
}

void StateChargeConstI::Reset(){
    // return CapCheckStates::IDLE;
}

void StateChargeConstI::ActionAfterFailure(){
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
    CapacityCheck::GetInstance().Invalidate(0);
}


}
}