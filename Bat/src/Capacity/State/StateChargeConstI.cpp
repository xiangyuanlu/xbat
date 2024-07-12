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
//todo 异常,停在该阶段

    auto group = grp_mgr.GetGroup(gno);
    if(nullptr == group){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        ActionAfterFailure();
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 04");
        return CapCheckStates::IDLE;
    }
    auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
    //涓流充电
    float i_out_target = 0.2 * std_cap;


    SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
    bool ret = dcm.SetChargeCurrentOut(i_out_target);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 05");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(1000ms);

    SPDLOG_TRACE("+++ set charge out target vol:{0}", 56);
    ret = dcm.SetChargeVolOut(56);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 06");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(1000ms);

    SPDLOG_TRACE("+++ open charge in");
    dcm.OpenChargeIn();

    SPDLOG_TRACE("+++ open charge out");
    dcm.OpenChargeOut();

    SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
    ret = dcm.SetChargeCurrentOut(i_out_target);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 05");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(2000ms);

    SPDLOG_TRACE("+++ set charge out target vol:{0}", 56);
    ret = dcm.SetChargeVolOut(56);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 06");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(10000ms);


    while(true){

        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
 
    //单体电池的最大温度是否超标
        if(t_max > 85){
            dcm.CloseChargeOut();
            std::this_thread::sleep_for(1000ms);
            continue;
        }else{
            dcm.OpenChargeOut();
        }

        ret = dcm.QueryChargeCurrentOut();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 01");
            return CapCheckStates::IDLE;
        }
        float i_charge_out = dcm.GetChargeCurrentOut();
        i_out_target = 0.2 * std_cap;
        float i_diff = i_out_target - i_charge_out;
        if(fabs(i_diff) > 2){
            SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
            bool ret = dcm.SetChargeCurrentOut(i_out_target);
            if(false == ret){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
                SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 05");
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(2000ms);

            SPDLOG_TRACE("+++ set charge out target vol:{0}", 56);
            ret = dcm.SetChargeVolOut(56);
            if(false == ret){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
                SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> IDLE 06");
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(10000ms);
        }


        ret = dcm.QueryVoltageOutDischarge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 05");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        float v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("+++ after query charge out vol v:{0}", v_charge_out);


        ret = dcm.QueryTemp();
        if(false == ret){
            SPDLOG_INFO("+++ query temp no rsp");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL-> IDLE 00");
            return CapCheckStates::IDLE;
        }
        float dc_temp = dcm.GetMaxTemp();
        SPDLOG_INFO("+++ after query temp:{}", dc_temp);

        float current_ai = Tool::MeasureCurrentAi(gno);

        if(v_charge_out >= 56 && 0.02 * std_cap >  current_ai){
            auto &dcm = DcManager::GetInstance();
            dcm.CloseChargeOut();
            std::this_thread::sleep_for(100ms);
            dcm.CloseChargeIn();
            std::this_thread::sleep_for(100ms);
            while(true){

                ret = dcm.QueryVoltageOutDischarge();
                if(false == ret){
                    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
                    SPDLOG_INFO("------------> CAP_CHARGE -> IDLE 05");
                    ActionAfterFailure();
                    return CapCheckStates::IDLE;
                }
                v_charge_out = dcm.GetChargeVolOut();
                SPDLOG_TRACE("+++ after query charge out vol v:{0}", v_charge_out);
                if(54 >= v_charge_out){
                    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
                    std::this_thread::sleep_for(5ms);
                    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
                    SPDLOG_INFO("+++ set DO1_OUT to 0");
                    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
                    std::this_thread::sleep_for(100ms);
                    return CapCheckStates::IDLE;
                }
            }
        }
    }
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
    auto &dcm = DcManager::GetInstance();
    dcm.CloseChargeOut();
    std::this_thread::sleep_for(100ms);
    dcm.CloseChargeIn();
    std::this_thread::sleep_for(100ms);

    CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);


    CapacityCheck::GetInstance().Invalidate(0);
}

CapCheckStates StateChargeConstI::AbortAction(){
    return CapCheckStates::IDLE;
}

}
}