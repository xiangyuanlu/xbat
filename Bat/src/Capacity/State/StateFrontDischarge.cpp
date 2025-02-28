#include "Capacity/State/StateFrontDischarge.h"
#include "Capacity/CapacityCheck.h"

namespace Xbat {
namespace Capacity {

CapCheckStates StateFrontDischarge::Do(){
    SPDLOG_INFO("--------------------------------start Front Discharge---");
    auto &dcm = DcManager::GetInstance();
    dcm.SwitchRoom(3);
    SPDLOG_TRACE("root switch to 3");
    int gno = CapacityCheck::GetInstance().GetGroupNo();


    Config::IoBody do1{"DO1_OUT",1};
    Config::IoBody do2{"DO2_OUT",1};
    vector<Config::IoBody> dos{do1, do2};
    Config::ConfigGpio::GetInstance().Set(dos);
    CapacityCheck::GetInstance().GetCheckInfo().check_status = CapCheckStates::CAP_PRE_DISCHARGE;

    CheckParam c_param =  CapacityCheck::GetInstance().GetParam(gno);
    float i_out_dest = c_param.i_discharge;
    float i_param_dis = c_param.i_discharge;
    //close
    // SPDLOG_INFO("+++ discharge in & out");
    // bool ret_2 = dcm.CloseDischargeIn();
    // bool ret_4 = dcm.CloseDischargeOut();
    bool ret_5 = dcm.QueryTemp();
    if(false == ret_5||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
    // if(false == ret_5){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query temp rsp null");
        return ActionAfterFailure();
    }
    float temp = dcm.GetMaxTemp();
    CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
    CapacityCheck::GetInstance().Invalidate(0);
    SPDLOG_TRACE("after query dc temp max:{0}", temp);

    //放电模块默认开关机及默认电压限制设置已在探测阶段完成.此处不需要再设置

    //20A恒流输出
    SPDLOG_INFO("+++ set discharge out i:{0}", i_out_dest);
    bool ret = dcm.SetDischargeCurrentOut(i_out_dest);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set discharge out i rsp null");
        return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }

    std::this_thread::sleep_for(1000ms);

    if(0 != abort_){
        return AbortAction();
    }
    ret = dcm.QueryVoltageOutDischarge();
    if(false == ret){
        SPDLOG_ERROR("query Voltage Out Discharge rsp null, will retry after sleep 10s");
        int i = 0;
        while(i < 6){
            ret = dcm.QueryVoltageOutDischarge();
            i = i + 1;
            if(true == ret){
                break;
            }
        }
        std::this_thread::sleep_for(2000ms);
    }
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query dis vol out rsp null");
        return ActionAfterFailure();
    }
    //采集母线电压
    float v_bus = dcm.GetDischargeVolOut();
    SPDLOG_INFO("+++ after query discharge vol out as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    SPDLOG_INFO("+++ set discharge out vol:{0}", v_bus + 1);
    ret = dcm.SetDischargeVolOut(v_bus + 1);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis vol out rsp null");
        return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }
    std::this_thread::sleep_for(1000ms);
    if(0 != abort_){
        return AbortAction();
    }
    // //???采集电池组电流
    // float current_ai = Tool::MeasureCurrentAi(gno);
    // CapacityCheck::GetInstance().GetCheckInfo().i_k1 = dcm.GetChargeVolIn();
    // CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;

    SPDLOG_INFO("+++ open discharge in & out");
    if(false == dcm.OpenDischargeIn() || false == dcm.OpenDischargeOut()||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE open dis in&out rsp null");
        return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }
    std::this_thread::sleep_for(2000ms);
    if(0 != abort_){
        return AbortAction();
    }

    SPDLOG_INFO("+++ set discharge out i:{0}", i_out_dest);
    ret = dcm.SetDischargeCurrentOut(i_out_dest);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out i rsp null");
        return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }
    std::this_thread::sleep_for(1000ms);
    if(0 != abort_){
        return AbortAction();
    }

    SPDLOG_INFO("+++ set discharge out vol:{0}", v_bus + 1);
    ret = dcm.SetDischargeVolOut(v_bus + 1);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out vol rsp null");
        return ActionAfterFailure();
    }

//    std::this_thread::sleep_for(20000ms);
    for (int i = 0; i < 5; i++){
        bool ret_5 = dcm.QueryTemp();
        if(false == ret_5||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query temp rsp null");
            return ActionAfterFailure();
        }
        float temp = dcm.GetMaxTemp();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);
        SPDLOG_TRACE("after query dc temp max:{0}", temp);
        std::this_thread::sleep_for(4000ms);
        if(0 != abort_){
            return AbortAction();
        }
    }

    ret = dcm.QueryVoltageOutDischarge();
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query dis out vol rsp null");
        return ActionAfterFailure();
    }
    //采集母线电压
    v_bus = dcm.GetDischargeVolOut();
    SPDLOG_INFO("query discharge vol out as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    ret = dcm.QueryVoltageInDischarge();
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query dis in vol rsp null");
        return ActionAfterFailure();
    }
    //采集母线电压
    float v_dc_in = dcm.GetDischargeVolIn();
    SPDLOG_INFO("query discharge vol in v_bat:{0}", v_dc_in);
    std::this_thread::sleep_for(1000ms);
    if(0 != abort_){
        return AbortAction();
    }

    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr == group){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE gno:{0} group get nullptr", gno);
        return ActionAfterFailure();
    }

    time_t tm_start = time(NULL);
    time_t tm_emd = tm_start;
    float current_ai = 0;
    //30
    while (tm_emd - tm_start < 60){
        tm_emd = std::time(nullptr);
        current_ai = Tool::MeasureCurrentAi(gno);   //负
        SPDLOG_INFO("query current_ai:{0}", current_ai);
        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;

        float i_3 = group->GetGroupILoad();
        if((fabs(current_ai) >= fabs(i_3)) &&( fabs( current_ai) > 1.1 * 20)){
            SPDLOG_INFO("cap discharge power loss current_ai:{0}  i_3:{1}  i_threshold:{2}", current_ai, i_3, 22);
            return ActionAfterFailure();
        }

        if(current_ai > -(i_param_dis-1)){
            i_out_dest = i_out_dest + 1;
            SPDLOG_INFO("+++ set discharge out i:{0}", i_out_dest);
            ret = dcm.SetDischargeCurrentOut(i_out_dest);
            if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
                SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out i rsp null");
                return ActionAfterFailure();
            }
            std::this_thread::sleep_for(2000ms);         
        }else if(current_ai < -(i_param_dis+1)){
            i_out_dest = i_out_dest - 1;
            SPDLOG_INFO("+++ set discharge out i:{0}", i_out_dest);
            ret = dcm.SetDischargeCurrentOut(i_out_dest);
            if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
                SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out i rsp null");
                return ActionAfterFailure();
            }
            std::this_thread::sleep_for(2000ms);         
        }

        if(0 != abort_){
            return AbortAction();
        }

        ret_5 = dcm.QueryTemp();
        if(false == ret_5||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query temp rsp null");
            return ActionAfterFailure();
        }

        temp = dcm.GetMaxTemp();
        SPDLOG_INFO("after query temp:{0}", temp);
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);
        if(temp > 85){
            SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE 12 rsp null");
            return ActionAfterFailure();
        }
        std::this_thread::sleep_for(1000ms);
    }

    if(0 != abort_){
        return AbortAction();
    }

    auto ginfo = group->GetGroupInfo();
    float cur_range = ginfo.cur_range;

    float i_dff_allow = 0.01 * cur_range;
    if( fabs(current_ai) < (i_param_dis - i_dff_allow)  || fabs(current_ai) > (i_param_dis + i_dff_allow)){
        SPDLOG_INFO("------------------> FRONT_DISCHARGE -> IDLE current_ai illegal value:{0} range[{1},{2}]",current_ai,i_param_dis - i_dff_allow, i_param_dis + i_dff_allow);
        return ActionAfterFailure();
    }
    SPDLOG_INFO("------------> state switch to CAP_DISCHARGE");

    return CapCheckStates::CAP_DISCHARGE;
}

CapCheckStates StateFrontDischarge::ActionAfterFailure(){
    ExitAction();
    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::SELF_CHECK_FAILED);
    CapacityCheck::GetInstance().ConsCompleteEvent();
    CapacityCheck::GetInstance().Invalidate(0);
    return CapCheckStates::IDLE;
    // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "闭合";
}

CapCheckStates StateFrontDischarge::Abort(uint8_t type){
    abort_ = type;
    return CapCheckStates::IDLE;
}

CapCheckStates StateFrontDischarge::GetState(){
    return CapCheckStates::CAP_PRE_DISCHARGE;
}

CapCheckStates StateFrontDischarge::AbortAction(){
    ExitAction();
    SPDLOG_DEBUG("front_dis_abort type:{0}", abort_);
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
    return CapCheckStates::IDLE;
}


void StateFrontDischarge::ExitAction(){
    auto &dcm = DcManager::GetInstance();
    dcm.CloseDischargeIn();
    std::this_thread::sleep_for(100ms);
    dcm.CloseDischargeOut();

    Config::IoBody do1{"DO1_OUT",0};
    Config::IoBody do2{"DO2_OUT",0};
    vector<Config::IoBody> dos{do1, do2};
    Config::ConfigGpio::GetInstance().Set(dos);
    CapacityCheck::GetInstance().GetCheckInfo().check_status = CapCheckStates::IDLE;

    CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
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


void StateFrontDischarge::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateFrontDischarge::Clear(){
}

void StateFrontDischarge::Reset(){
}

void StateFrontDischarge::SetGroupNo(int gno){
;
}

}
}