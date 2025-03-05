#include "Capacity/State/StateD1.h"
#include "Capacity/CapacityCheck.h"
namespace Xbat {
namespace Capacity {


CapCheckStates StateD1::Do(){
    abort_ = 0;
    SPDLOG_INFO("--------------------------------start D Check---");
    auto &dcm = DcManager::GetInstance();
    dcm.SwitchRoom(2);
    SPDLOG_TRACE("root switch to 2");
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    CapacityCheck::GetInstance().GetCheckInfo().alarm_d1 = "-";
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_CHECK;
    // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "断开";
    //???k1默认是开开始关
    Config::IoBody do1{"DO1_OUT",1};
    Config::IoBody do2{"DO2_OUT",0};
    vector<Config::IoBody> dos{do1, do2};
    Config::ConfigGpio::GetInstance().Set(dos);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    CapacityCheck::GetInstance().GetCheckInfo().check_status = CapCheckStates::D1;

    bool ret_5 = dcm.QueryTemp();
    if(false == ret_5||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> D1 -> IDLE  query temp rsp null");
        return ActionAfterFailure();
    }
    float temp = dcm.GetMaxTemp();
    CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
    SPDLOG_TRACE("after query temp :{0}", temp);
    std::this_thread::sleep_for(100ms);

    bool ret = dcm.QueryVoltageInCharge();
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> D1 -> IDLE query charge in vol rsp null");
        return ActionAfterFailure();
    }
    //采集母线电压
    float v_bus = dcm.GetChargeVolIn();
    SPDLOG_INFO("after query charge vol in as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    SPDLOG_INFO("+++ set charge out i:{0}", 20);
    ret = dcm.SetChargeCurrentOut(20);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> D1 -> IDLE set charge out i rsp null");
        return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }

    std::this_thread::sleep_for(1000ms);

    SPDLOG_INFO("+++ set charge out vol:{0}", v_bus + 1);
    ret = dcm.SetChargeVolOut(v_bus + 1);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> D1 -> IDLE set charge out vol0 rsp null");
        return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }

    std::this_thread::sleep_for(3000ms);

    if(0 != abort_){
        return AbortAction();
    }

    SPDLOG_INFO("+++ open charge in & out");
    if(false == dcm.OpenChargeIn() || false == dcm.OpenChargeOut()||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> D1 -> IDLE open charge in & out rsp null");
        return ActionAfterFailure();
    }

    std::this_thread::sleep_for(2000ms);
    if(0 != abort_){
        return AbortAction();
    }
    time_t tm_start = time(NULL);
    time_t tm_emd = tm_start;
    //30
    auto group = GroupManager::GetInstance().GetGroup(gno);
    auto gparam = group->GetGroupParam();

    // SPDLOG_INFO("+++ set charge out i:{0}", 20);
    // ret = dcm.SetChargeCurrentOut(20);
    // if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
    //     SPDLOG_ERROR("------------------> D1 -> IDLE set charge out i rsp null");
    //     return ActionAfterFailure();
    // }
    // std::this_thread::sleep_for(1000ms);

    while (tm_emd -tm_start < 30){
        tm_emd = std::time(nullptr);

        if(0 != abort_){
            return AbortAction();
        }

        SPDLOG_INFO("+++ set charge out vol:{0}", v_bus + 1);
        bool ret = dcm.SetChargeVolOut(v_bus + 1);
        if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            SPDLOG_ERROR("------------------> D1 -> IDLE set charge out vol rsp null");
            return ActionAfterFailure();
        }
        // std::this_thread::sleep_for(20000ms);
        // do not sleep 20s one_time
        for(int i=0; i<5;i++){
            if(0 != abort_){
                return AbortAction();
            }

            float current_ai = Tool::MeasureCurrentAi(gno);
            float i_3 = group->GetGroupILoad();
            if((current_ai < gparam.dc_cur) && (fabs( current_ai) >= fabs(i_3))){
                SPDLOG_ERROR("------------------> D1 -> IDLE power loss ai:{0} > i3:{1}", current_ai, i_3);
                return ActionAfterFailure();
            }

            bool ret_5 = dcm.QueryTemp();
            if(false == ret_5||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
                SPDLOG_ERROR("------------------> D1 -> IDLE  query temp rsp null");
                return ActionAfterFailure();
            }
            float temp = dcm.GetMaxTemp();
            SPDLOG_TRACE("after query temp :{0}", temp);
            std::this_thread::sleep_for(4000ms);
        }

        ret = dcm.QueryVoltageInCharge();
        if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            SPDLOG_ERROR("------------------> D1 -> IDLE query charge in vol rsp null");
            return ActionAfterFailure();
        }
        //采集母线电压
        float v_bus = dcm.GetChargeVolIn();
        SPDLOG_TRACE("after query charge in vol as v_bus:{0}", v_bus);
        std::this_thread::sleep_for(100ms);

        ret = dcm.QueryVoltageOutCharge();
        if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            SPDLOG_ERROR("------------------> D1 -> IDLE query charge out vol rsp null");
            return ActionAfterFailure();
        }
        float v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("after query charge out vol as v_charge_out:{0}", v_charge_out);

        CapacityCheck::GetInstance().GetCheckInfo().v_d1 = v_charge_out - v_bus;
        CapacityCheck::GetInstance().Invalidate(0);
        std::this_thread::sleep_for(100ms);

        if(0 != abort_){
            return AbortAction();
        }
        float current_ai = Tool::MeasureCurrentAi(gno);
        float i_3 = group->GetGroupILoad();
        if((current_ai < gparam.dc_cur) && (fabs( current_ai) >= fabs(i_3))){
            SPDLOG_ERROR("------------------> D1 -> IDLE power loss ai:{0} > i3:{1}", current_ai, i_3);
            return ActionAfterFailure();
        }
        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);

        if(false == dcm.QueryChargeCurrentOut()||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            return ActionAfterFailure();
        }
        float i_dc_out = dcm.GetChargeCurrentOut();
        SPDLOG_TRACE("after query charge out i :{0}  current_ai:{1}", i_dc_out, current_ai);

        float i_diff = i_dc_out - current_ai;
        // CapacityCheck::GetInstance().GetCheckInfo().i_d1 = 20+current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().i_d1 = i_diff;
        CapacityCheck::GetInstance().Invalidate(0);
        std::this_thread::sleep_for(100ms);

        if(i_diff < 18 || i_diff > 22){
            //通过k1的电流为20A
            SPDLOG_TRACE("+++ set charge out 20+ai to:{0}", 20+current_ai);
            ret = dcm.SetChargeCurrentOut(20 + current_ai);
            if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
                SPDLOG_ERROR("------------------> K1K2 -> IDLE set charge out i rsp null");
                return ActionAfterFailure();
            }
            std::this_thread::sleep_for(1000ms);
        }else{
            break;
        }
    }
    float i_dc_out = dcm.GetChargeCurrentOut();
    float current_ai = Tool::MeasureCurrentAi(gno);
    float i_diff = i_dc_out - current_ai;
    SPDLOG_TRACE("query i i_dc_out:{0}  current_ai:{1}  i_diff:{2}", i_dc_out, current_ai, i_diff);
    CapacityCheck::GetInstance().GetCheckInfo().i_d1 = i_diff;
    if(i_diff < 18 || i_diff > 22){
            SPDLOG_ERROR("------------------> D1 -> i_d1 do not reach 20");
            return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }

    ret = dcm.QueryVoltageOutCharge();
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> D1 -> IDLE 10 rsp null");
        return ActionAfterFailure();
    }
    float v_charge_out = dcm.GetChargeVolOut();

    ret = dcm.QueryVoltageInCharge();
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> D1 -> IDLE query charge in vol rsp null");
        return ActionAfterFailure();
    }
    //采集母线电压
    v_bus = dcm.GetChargeVolIn();
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;;
    CapacityCheck::GetInstance().Invalidate(0);
    SPDLOG_TRACE("after query charge vol v_out:{0}  v_bus:{1}", v_charge_out, v_bus);
    std::this_thread::sleep_for(100ms);

    if(fabs(v_charge_out - v_bus) > 0.9){
        SPDLOG_ERROR("------------------> D1 -> IDLE 16 v_bus:{0} - v_charge_out:{1} > 0.9");
        return ActionAfterFailure();
    }else{
        CapacityCheck::GetInstance().GetCheckInfo().alarm_d1 = "正常";
        CapacityCheck::GetInstance().Invalidate(0);
    }
    std::this_thread::sleep_for(100ms);

    SPDLOG_INFO("+++ close charge in & out");
    DcManager::GetInstance().CloseChargeIn();
    std::this_thread::sleep_for(100ms);
    DcManager::GetInstance().CloseChargeOut();
    std::this_thread::sleep_for(100ms);

    Config::IoBody do11{"DO1_OUT",0};
    vector<Config::IoBody> dos1{do11};
    Config::ConfigGpio::GetInstance().Set(dos1);
    SPDLOG_INFO("+++ set DO1_OUT to 0");

    SPDLOG_INFO("------------------------> state switch to CAP_PRE_DISCHARGE");

    if(CapCheckStates::CAP_PRE_DISCHARGE == CapacityCheck::GetInstance().GetDestState()){
        CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_CHARGE;
    }

    return CapCheckStates::CAP_PRE_DISCHARGE;
}


CapCheckStates StateD1::ActionAfterFailure(){
    ExitAction();
    if(CapacityCheck::GetInstance().GetCheckInfo().time_start > 0){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
    }
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::SELF_CHECK_FAILED);
    CapacityCheck::GetInstance().ConsCompleteEvent();
    CapacityCheck::GetInstance().Invalidate(0);
    return CapCheckStates::IDLE;
}


CapCheckStates StateD1::Abort(uint8_t type){
    SPDLOG_INFO("++++++ recv abort");
    abort_ = type;
    return CapCheckStates::IDLE;
}

CapCheckStates StateD1::GetState(){
    return CapCheckStates::D1;
}

CapCheckStates StateD1::AbortAction(){
    ExitAction();
    switch (abort_)
    {
    case 1:
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::USER_STOP;
        RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::USER_STOP);
        break;
    case 2:
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::EMERGENT_STOP;
        RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::EMERGENT_STOP);
        break;
    case 3:
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NORTH_ERROR;
        RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::NORTH_ERROR);
        break;
    case 4:
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::KE_STOP;
        RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::KE_STOP);
        break;
    default:
        break;
    }
    CapacityCheck::GetInstance().ConsCompleteEvent();
    CapacityCheck::GetInstance().Invalidate(0);
    abort_ = 0;
    SPDLOG_ERROR("------------------> D1 -> IDLE abort is:{0}", abort_);
    return CapCheckStates::IDLE;
}

void StateD1::ExitAction(){
    DcManager::GetInstance().CloseChargeIn();
    std::this_thread::sleep_for(100ms);
    DcManager::GetInstance().CloseChargeOut();

    Config::IoBody do1{"DO1_OUT",0};
    vector<Config::IoBody> dos{do1};
    Config::ConfigGpio::GetInstance().Set(dos);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    CapacityCheck::GetInstance().GetCheckInfo().check_status = CapCheckStates::IDLE;
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
    if(CapacityCheck::GetInstance().GetCheckInfo().time_start > 0){
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);
    }
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr != group){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
        RecordManager::GetInstance().RecordUpdate(CapacityCheck::GetInstance().GetCheckInfo().tm_dis,
                CapacityCheck::GetInstance().GetCheckInfo().volume_dis , gv, v_min);
        CapacityCheck::GetInstance().GetCheckInfo().v_bat_stop_min = v_min;
    }else{
        RecordManager::GetInstance().RecordUpdate(CapacityCheck::GetInstance().GetCheckInfo().tm_dis,
                CapacityCheck::GetInstance().GetCheckInfo().volume_dis , FLOAT_MIN, FLOAT_MIN);
    }
}

void StateD1::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
};

void StateD1::Clear(){
}

void StateD1::Reset(){
}

void StateD1::SetGroupNo(int gno){
;
}

}
}