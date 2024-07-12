#include "Capacity/State/StateChargeConstV.h"
#include "Capacity/CapacityCheck.h"
#include "G3000Manager.h"
#include "ConfigGroup.h"

namespace Xbat {
namespace Capacity {

CapCheckStates StateChargeConstV::Do(){
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    auto& dcm = DcManager::GetInstance();
    auto& g_cfgm = Config::ConfigGroup::GetInstance();
    GroupManager& grp_mgr = GroupManager::GetInstance();

    auto g_info = g_cfgm.GetGroupInfo(gno);
    float std_info_cap = g_info.std_cap;


    SPDLOG_TRACE("+++ set charge out target i:{0}", 10);
    bool ret = dcm.SetChargeCurrentOut(10);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        SPDLOG_INFO("------------> CAP_CHARGE_CONST_V -> IDLE 05");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }

    SPDLOG_TRACE("+++ set charge out target vol:{0}", 56.8);
    ret = dcm.SetChargeVolOut(56.8);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
        SPDLOG_INFO("------------> CAP_CHARGE_CONST_V -> IDLE 06");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(2000ms);

    while(true){
        ret = dcm.QueryVoltageInCharge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_V -> IDLE 01");
            return CapCheckStates::IDLE;
        }
        float v_bus = dcm.GetChargeVolIn();
        CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
        SPDLOG_TRACE("+++ after query charge in vol as v_bus:{0}", v_bus);

        float dc_temp = 100.0f;
        bool ret = dcm.QueryTemp();
        if(false == ret){
            SPDLOG_INFO("+++ query temp no rsp");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
            ActionAfterFailure();
            SPDLOG_INFO("------------> CAP_CHARGE_CONST_V-> IDLE 00");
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

        float current_ai = Tool::MeasureCurrentAi(gno);

        if(current_ai < std_info_cap * 0.01){
            SPDLOG_INFO("+++ ai < cap*0.01  ai:{0}  cap:{1}", current_ai, std_info_cap);

            dcm.CloseChargeOut();
            dcm.CloseChargeOut();
            std::this_thread::sleep_for(1000ms);

            while (true){
                ret = dcm.QueryVoltageOutCharge();
                if(false == ret){
                    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
                    ActionAfterFailure();
                    SPDLOG_INFO("------------> CAP_CHARGE_CONST_V -> IDLE 02");
                    return CapCheckStates::IDLE;
                }
                float v_charge_out = dcm.GetChargeVolOut();
                SPDLOG_TRACE("+++ after query charge out vol as v_bus:{0}", v_charge_out);

                if(v_charge_out  > 53.2 && v_charge_out < 53.8){

                    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
                    std::this_thread::sleep_for(5ms);
                    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
                    SPDLOG_INFO("+++ set DO1_OUT to 0");
                    std::this_thread::sleep_for(5ms);
                    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

                    return CapCheckStates::IDLE;
                }
                std::this_thread::sleep_for(500ms);
            }
        }
        std::this_thread::sleep_for(1000ms);
    }

    SPDLOG_INFO("------------------------>  state switch to IDLE");
    ActionAfterFailure();
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeConstV::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeConstV::GetState(){
    return CapCheckStates::CHARGE_CONST_V;
}

void StateChargeConstV::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateChargeConstV::Clear(){
    // return CapCheckStates::IDLE;
}

void StateChargeConstV::Reset(){
    // return CapCheckStates::IDLE;
}

void StateChargeConstV::ActionAfterFailure(){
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

CapCheckStates StateChargeConstV::AbortAction(){
    return CapCheckStates::IDLE;
}

}
}