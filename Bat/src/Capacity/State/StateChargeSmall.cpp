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
//todo 异常,停在该阶段
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_CHARGE;

    auto group = grp_mgr.GetGroup(gno);
    if(nullptr == group){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        ActionAfterFailure();
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CAP_CHARGE_SMALL because group is null");
        return CapCheckStates::CHARGE_SMALL;
    }
    auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min,r_max] = group->GetDataForCapCheck();
    //涓流充电
    float i_out_target = 0.01 * std_cap;


    SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
    bool ret = dcm.SetChargeCurrentOut(i_out_target);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CHARGE_SMALL set charge i out rsp null");
        ActionAfterFailure();
        return CapCheckStates::CHARGE_SMALL;
    }
    std::this_thread::sleep_for(1000ms);

    SPDLOG_TRACE("+++ set charge out target vol:{0}", 56);
    ret = dcm.SetChargeVolOut(56);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CAP_CHARGE_SMALL set charge v out rsp null");
        ActionAfterFailure();
        return CapCheckStates::CHARGE_SMALL;
    }
    std::this_thread::sleep_for(1000ms);

    SPDLOG_TRACE("+++ open charge in");
    dcm.OpenChargeIn();

    SPDLOG_TRACE("+++ open charge out");
    dcm.OpenChargeOut();

    SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
    ret = dcm.SetChargeCurrentOut(i_out_target);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CHARGE_SMALL set charge i out rsp null");
        ActionAfterFailure();
        return CapCheckStates::CHARGE_SMALL;
    }
    std::this_thread::sleep_for(2000ms);

    SPDLOG_TRACE("+++ set charge out target vol:{0}", 56);
    ret = dcm.SetChargeVolOut(56);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CAP_CHARGE_SMALL set charge v out rsp null");
        ActionAfterFailure();
        return CapCheckStates::CHARGE_SMALL;
    }
    std::this_thread::sleep_for(10000ms);
    auto gparam = group->GetGroupParam();

    while(true){

        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min,r_max] = group->GetDataForCapCheck();
        if((v_min >= 1.9  && 6 >=v_min) || v_min >= 11.4){
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CHARGE_CONST_I v_min >=11.4 || v_min > 1.9");
            return CapCheckStates::CHARGE_CONST_I;
        }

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
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CHARGE_SMALL query charge i out rsp null");
            return CapCheckStates::CHARGE_SMALL;
        }
        float i_charge_out = dcm.GetChargeCurrentOut();
        i_out_target = 0.01 * std_cap;
        float i_diff = i_out_target - i_charge_out;
        if(fabs(i_diff) > 2){
            SPDLOG_TRACE("+++ set charge out target i:{0}", i_out_target);
            bool ret = dcm.SetChargeCurrentOut(i_out_target);
            if(false == ret){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
                SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CHARGE_SMALL set charge i out rsp null");
                ActionAfterFailure();
                return CapCheckStates::CHARGE_SMALL;
            }
            std::this_thread::sleep_for(2000ms);

            SPDLOG_TRACE("+++ set charge out target vol:{0}", 56);
            ret = dcm.SetChargeVolOut(56);
            if(false == ret){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
                SPDLOG_INFO("------------> CAP_CHARGE_SMALL -> CHARGE_SMALL set charge v out rsp null");
                ActionAfterFailure();
                return CapCheckStates::CHARGE_SMALL;
            }
            std::this_thread::sleep_for(10000ms);
        }


        ret = dcm.QueryVoltageOutDischarge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
            SPDLOG_INFO("------------> CAP_CHARGE -> CHARGE_SMALL query discharge v out rsp null");
            ActionAfterFailure();
            return CapCheckStates::CHARGE_SMALL;
        }
        float v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("+++ after query charge out vol v:{0}", v_charge_out);


        bool ret = dcm.QueryTemp();
        if(false == ret){
            SPDLOG_INFO("+++ query temp no rsp");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_SMALL-> CHARGE_SMALL query temp rsp null");
            return CapCheckStates::CHARGE_SMALL;
        }
        float dc_temp = dcm.GetMaxTemp();
        SPDLOG_INFO("+++ after query temp:{}", dc_temp);

        float current_ai = Tool::MeasureCurrentAi(gno);


        SPDLOG_INFO("+++ current_ai:{0}", current_ai);
        //power loss
        // if(current_ai < 0){
        //     SPDLOG_INFO("------------> CAP_CHARGE -> idle because power loss ai:{0}", current_ai);
        //     dcm.CloseChargeOut();
        //     std::this_thread::sleep_for(100ms);
        //     dcm.CloseChargeIn();
        //     std::this_thread::sleep_for(100ms);

        //     Config::IoBody do1{"DO1_OUT",0};
        //     vector<Config::IoBody> dos{do1};
        //     Config::ConfigGpio::GetInstance().Set(dos);
        //     SPDLOG_INFO("+++ set DO1_OUT to 0");
        //     // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "闭合";
        //     CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_DISCHARGE;
        //     CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::POWER_LOSS;
        //     return CapCheckStates::IDLE;
        // }
        float i_3 = group->GetGroupILoad();

        if((current_ai < gparam.dc_cur) && (fabs( current_ai) >= fabs(i_3))){
            SPDLOG_ERROR("------------------> charge small -> IDLE power loss ai:{0} > i3:{1}", current_ai, i_3);
            Config::IoBody do1{"DO1_OUT",0};
            vector<Config::IoBody> dos{do1};
            Config::ConfigGpio::GetInstance().Set(dos);
            SPDLOG_INFO("+++ set DO1_OUT to 0");
            return CapCheckStates::IDLE;
        }
    }

    SPDLOG_INFO("------------------------>  state switch to CHARGE_CONST_I");
    ActionAfterFailure();
    return CapCheckStates::CHARGE_CONST_I;
}

CapCheckStates StateChargeSmall::Abort(uint8_t type){
    abort_ = type;
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_CHARGE;
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeSmall::GetState(){
    return CapCheckStates::CHARGE_SMALL;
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
    // CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
    // Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    // std::this_thread::sleep_for(5ms);
    // Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
    // SPDLOG_INFO("+++ set DO1_OUT to 0");
    // std::this_thread::sleep_for(5ms);
    // Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    // auto &dcm = DcManager::GetInstance();
    // dcm.CloseChargeIn();
    // dcm.CloseChargeOut();
}

CapCheckStates StateChargeSmall::AbortAction(){
    return CapCheckStates::IDLE;
}

void StateChargeSmall::SetGroupNo(int gno){
;
}

}
}