#include "Capacity/State/StateIdle.h"
#include "Capacity/CapacityCheck.h"

namespace Xbat {
namespace Capacity {


CapCheckStates StateIdle::Do(){
    auto &dcm = DcManager::GetInstance();

    bool ret = dcm.QueryVoltageInCharge();
    if(false == ret){
        SPDLOG_ERROR("------------------> IDLE -> IDLE query charge in vol rsp null");
        std::this_thread::sleep_for(2000ms);
        return ActionAfterFailure();
    }
    //采集母线电压,充电模块的输入电压
    float v_bus = dcm.GetChargeVolIn();
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;

    int soh_last = Config::ConfigGroup::GetInstance().GetCapSoh(group_no_);
    if( 0 == soh_last){
    auto group = GroupManager::GetInstance().GetGroup(group_no_);
    if(nullptr != group){
    auto bat_ptr = group->GetBattery(1);
    if(nullptr != bat_ptr){
        auto [rv, rt, soh] = bat_ptr->GetRemainData();
        soh_last = soh;
    }
    }}
    if(INIT_DATA_VALUE == soh_last || ERROR_DATA_VALUE == soh_last){
        soh_last = 100;
    }
    CapacityCheck::GetInstance().GetCheckInfo().soh = soh_last;
    CapacityCheck::GetInstance().Invalidate(0);

    std::this_thread::sleep_for(2000ms);

    // SPDLOG_INFO("------ in idle ---");
    return CapCheckStates::IDLE;
}

CapCheckStates StateIdle::Abort(uint8_t type){
    return CapCheckStates::IDLE;
}

CapCheckStates StateIdle::GetState(){
    return CapCheckStates::IDLE;
}

void StateIdle::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateIdle::Clear(){
}

void StateIdle::Reset(){
}

CapCheckStates StateIdle::AbortAction(){
    return CapCheckStates::IDLE;
}

CapCheckStates StateIdle::ActionAfterFailure(){
    return CapCheckStates::IDLE;
}

void StateIdle::SetGroupNo(int gno){
    group_no_ = gno;
}

}
}