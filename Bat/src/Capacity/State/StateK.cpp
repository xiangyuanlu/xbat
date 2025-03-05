#include "Capacity/State/StateK.h"
#include "Capacity/CapacityCheck.h"
#include "G3000Manager.h"
#include <math.h>

namespace Xbat {
namespace Capacity {


//??KDO失败了怎么办?cap会继续调用do的

CapCheckStates StateK::PreCheck(){
    SPDLOG_INFO("--------------------------------start PreCheck---");
    auto &dcm = DcManager::GetInstance();
    bool ret = dcm.QueryTemp();

    // CapacityCheck::GetInstance().GetCheckInfo().time_start = time(NULL);
    CapacityCheck::GetInstance().Invalidate(0);

    auto action_failed = [&](){
        // SPDLOG_ERROR("------ action 0---");
        // RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::SELF_CHECK_FAILED);
        // SPDLOG_ERROR("------ action 1---");
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // SPDLOG_ERROR("------ action 2---");
        // CapacityCheck::GetInstance().Invalidate(0);
        // SPDLOG_ERROR("------ action 3---");
    };

    if(false == ret){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_ERROR("PreCheck failed, dcdc get temp failed");
        return CapCheckStates::IDLE;
    }

    auto &am = AlarmManager::GetInstance();
    if(0 != am.GetAlarmSize())
    {
            // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
            // CapacityCheck::GetInstance().Invalidate(0);
            action_failed();
            SPDLOG_INFO("PreCheck failed, comm alarm size not zero");
            return CapCheckStates::IDLE;
    }

    int gno = CapacityCheck::GetInstance().GetGroupNo();
    auto group = GroupManager::GetInstance().GetGroup(gno);

    if(nullptr == group){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_ERROR("PreCheck failed, group get null, group_no:{0}", gno);
        return CapCheckStates::IDLE;       
    }

    auto ginfo = group->GetGroupInfo();
    auto gparam = group->GetGroupParam();

    float v_bottom  = ginfo.std_vol > 6 ? 10.8 : 1.8;
    auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
    if(v_min < v_bottom){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_INFO("PreCheck failed, v_min:{0} < v_bottom:{1}", v_min, v_bottom);
        return CapCheckStates::IDLE;               
    }

    if(r_rate_max > 50){
        // CapacityCheck::GetInstance().GetCheckInfo(gno).check_failed = CapCheckFailed::NO_RSP;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_INFO("PreCheck failed, r_rate:{0} large than 0.5", r_rate_max);
        return CapCheckStates::IDLE;               
    }

    if(gv < 43.2){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_INFO("PreCheck failed, group v:{0} < 43.2", gv);
        return CapCheckStates::IDLE;               
    }

// tuple<int, float, float, int, int, int> Group::GetGroupData() {
//   return {batterys_.size(), groupIValue_, groupVValue_, chargeStatus_, remainVolume_, remainTime_};
// }
    auto[bat_size, grp_i, grp_v, ch_status, remain_vol, remain_tm] = group->GetGroupData();

    float current_ai = Tool::MeasureCurrentAi(gno);

    if(current_ai < gparam.dc_cur || current_ai > gparam.c_cur){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_INFO("PreCheck failed, current_ai:{0} out of range dc_cur:{1}  c_cur:{2}", current_ai, gparam.dc_cur, gparam.c_cur);
        return CapCheckStates::IDLE;               
    }

    auto [t1,t2,xx] = G3000Manager::GetInstance().GetEnvData();
    float t_env_level = (t1+t2) / 2;
    if(t_env_level < 5 || t_env_level > 45){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_INFO("PreCheck failed, temp env out of range t1:{0} t2:{1}", t1, t2);
        return CapCheckStates::IDLE;
    }

    if((t_max > t_env_level + 5) ||(t_min < t_env_level - 5)){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_INFO("PreCheck failed, temp bat out of range t_min:{0} t_max:{1} t_evn_level:{2}", t_min, t_max, t_env_level);
        return CapCheckStates::IDLE;
    }

    ret = dcm.QueryVoltageInCharge();
    if(false == ret){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_ERROR("PreCheck failed, dcdc query vol in charge failed");
        return CapCheckStates::IDLE;
    }
    float v_bus = dcm.GetChargeVolIn();
    SPDLOG_TRACE("after query charge vol in as v_bus:{0}", v_bus);
    if (v_bus > 58.5 || v_bus < 43.2){
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        SPDLOG_INFO("PreCheck failed, v_bus:{0} out of range  [43.2, 58.5]", v_bus);
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(100ms);

    float i_3 = group->GetGroupILoad();
    float i_1 = i_3 - gi;
    if(0 >= i_1){
        SPDLOG_INFO("PreCheck failed  i1 <= 0 group_i:{0} i_3:{1}", gi, i_3);
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().Invalidate(0);
        action_failed();
        return CapCheckStates::IDLE;
    }

    return CapCheckStates::K1K2;
}

CapCheckStates StateK::Do(){
    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_FAILED;
    if( CapCheckStates::IDLE == PreCheck()){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE  PreCheck failed");
        return ActionAfterFailure();
    }
    SPDLOG_INFO("--------------------------------start K Check---");
    auto &dcm = DcManager::GetInstance();
    dcm.SwitchRoom(0);
    SPDLOG_TRACE("root switch to 0");
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    auto group = GroupManager::GetInstance().GetGroup(gno);
    //0 modify to 1
    auto bat_ptr = group->GetBattery(1);
    if(nullptr == bat_ptr){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE  bat index 0 null");
        return ActionAfterFailure();
    }

    float i_dis =  CapacityCheck::GetInstance().GetParam(gno).i_discharge;

    auto [t1_v, t2_v, relay_sts] = G3000Manager::GetInstance().GetEnvData();
    float t_env = (t1_v + t2_v) / 2;
    float cap_vol = group->GetCapVol(i_dis, t_env);

    // int soh_last = Config::ConfigGroup::GetInstance().GetCapSoh(gno);
    // if(0 == soh_last){
    //     auto [rv, rt, soh] = bat_ptr->GetRemainData();
    //     soh_last = soh;
    // }
    // if(true == abort_){
    //     return AbortAction();
    // }
    // CapacityCheck::GetInstance().GetCheckInfo().soh = soh_last;
    CapacityCheck::GetInstance().GetCheckInfo().check_status = CapCheckStates::K1K2;
    CapacityCheck::GetInstance().GetCheckInfo().status_str = CapCheckStatusName[CapCheckStates::K1K2];
    // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "闭合";
    // CapacityCheck::GetInstance().GetCheckInfo().k2_k3_status = "闭合";
    CapacityCheck::GetInstance().GetCheckInfo().volume_dis = 0;
    CapacityCheck::GetInstance().GetCheckInfo().volume = cap_vol;
    CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "-";
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_CHECK;

    CapacityCheck::GetInstance().Invalidate(0);



    dcm.SwitchRoom(1);
    SPDLOG_TRACE("root switch to 1");

    Config::IoBody do1{"DO1_OUT",0};
    Config::IoBody do2{"DO2_OUT",0};
    vector<Config::IoBody> dos{do1, do2};
    Config::ConfigGpio::GetInstance().Set(dos);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    if(0 != abort_){
        return AbortAction();
    }
    //close
    // bool ret_1 = dcm.CloseChargeIn();
    // bool ret_2 = dcm.CloseDischargeIn();
    // bool ret_3 = dcm.CloseChargeOut();
    // bool ret_4 = dcm.CloseDischargeOut();
    //pre check has been queryed
    float temp = dcm.GetMaxTemp();
    CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
    SPDLOG_TRACE("after query dc temp max:{0}", temp);

    bool ret = dcm.QueryVoltageOutCharge();
    if(false == ret ||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE  query charge out vol rsp null");
        return ActionAfterFailure();
    }
    float v_charge_out = dcm.GetChargeVolOut();
    SPDLOG_TRACE("after query charge dc out vol:{0}", v_charge_out);

    if(0 != abort_){
        return AbortAction();
    }

    ret = dcm.QueryVoltageInCharge();
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE query charge in vol rsp null");
        return ActionAfterFailure();
    }
    //采集母线电压
    float v_bus = dcm.GetChargeVolIn();
    SPDLOG_TRACE("after query charge vol in as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    if(0 != abort_){
        return AbortAction();
    }
    float current_ai = Tool::MeasureCurrentAi(gno);

    if(0 != abort_){
        return AbortAction();
    }

    SPDLOG_TRACE("+++ set charge out v_bus+1 vol:{0}", v_bus + 1);
    ret = dcm.SetChargeVolOut(v_bus + 1);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE set charge out vol rsp null");
        return ActionAfterFailure();
    }
    std::this_thread::sleep_for(100ms);

    if(0 != abort_){
        return AbortAction();
    }

    SPDLOG_TRACE("+++ set charge out i:{0}", 20);
    ret = dcm.SetChargeCurrentOut(20);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE set charge out current rsp null");
        return ActionAfterFailure();
    }

    if(0 != abort_){
        return AbortAction();
    }

    // IN 350   OUT 30
    SPDLOG_TRACE("+++ open charge in & out");
    if(false == dcm.OpenChargeIn() || false == dcm.OpenChargeOut()|| 0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE open charge in and out rsp null");
        return ActionAfterFailure();
    }
    std::this_thread::sleep_for(2000ms);

    if(0 != abort_){
        return AbortAction();
    }

    SPDLOG_TRACE("+++ set charge out v_bus+1 vol:{0}", v_bus + 1);
    ret = dcm.SetChargeVolOut(v_bus + 1);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE set charge out vol rsp null");
        return ActionAfterFailure();
    }
    std::this_thread::sleep_for(100ms);

    SPDLOG_TRACE("+++ set charge out i:{0}", 20);
    ret = dcm.SetChargeCurrentOut(20);
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE set charge out vol rsp null");
        return ActionAfterFailure();
    }

    auto gparam = group->GetGroupParam();

    float i_diff = 1;
    time_t tm_start = std::time(nullptr);
    time_t tm_end = tm_start;
    //30
    while (tm_end -tm_start < 30){

        if(0 != abort_){
            return AbortAction();
        }

        tm_end = std::time(nullptr);
        current_ai = Tool::MeasureCurrentAi(gno);
        float i_3 = group->GetGroupILoad();
        SPDLOG_TRACE(" +++ i_3:{0}  ai:{1}  param_dc:{2}", i_3, current_ai, gparam.dc_cur);

        if((current_ai < gparam.dc_cur) && (fabs( current_ai) >= fabs(i_3))){
            SPDLOG_ERROR("------------------> K1K2 -> IDLE power loss ai:{0} > i3:{1}", current_ai, i_3);
            return ActionAfterFailure();
        }

        if(false == dcm.QueryChargeCurrentOut()||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            return ActionAfterFailure();
        }
        float i_dc_out = dcm.GetChargeCurrentOut();
        SPDLOG_TRACE("after query charge i_out:{0}  ai:{1}", i_dc_out, current_ai);

        i_diff = i_dc_out - current_ai;

        ret = dcm.QueryVoltageInCharge();
        if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            SPDLOG_ERROR("------------------> K1K2 -> IDLE query charge in vol rsp null");
            return ActionAfterFailure();
        }
        v_bus = dcm.GetChargeVolIn();

        if(0 != abort_){
            return AbortAction();
        }

        bool ret_5 = dcm.QueryTemp();
        ret = dcm.QueryVoltageOutCharge();
        if(false == ret || false == ret_5||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
            SPDLOG_ERROR("------------------> K1K2 -> IDLE query temp or charge out vol rsp null");
            return ActionAfterFailure();
        }

        temp = dcm.GetMaxTemp();
        v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("after query charge v_out:{0}  v_in:{1}", v_charge_out, v_bus);

        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().i_k1 = i_diff;
        CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
        CapacityCheck::GetInstance().Invalidate(0);


        if(0 != abort_){
            return AbortAction();
        }

        if(i_diff < 18 || i_diff > 22){
            //通过k1的电流为20A
            SPDLOG_TRACE("+++ set charge out 20+ai to:{0}", 20+current_ai);
            ret = dcm.SetChargeCurrentOut(20 + current_ai);
            if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
                SPDLOG_ERROR("------------------> K1K2 -> IDLE set charge i out rsp null");
                return ActionAfterFailure();
            }

            if(0 != abort_){
                return AbortAction();
            }
            std::this_thread::sleep_for(1000ms);
        }else{
            break;
        }
    }

    if(0 != abort_){
        return AbortAction();
    }

    std::this_thread::sleep_for(1000ms);

    if(0 != abort_){
        return AbortAction();
    }
    //ai : i_bat    i_3:iload
    current_ai = Tool::MeasureCurrentAi(gno);
    float i_3 = group->GetGroupILoad();
    SPDLOG_TRACE(" +++ i_3:{0}  ai:{1}  param_dc:{2}", i_3, current_ai, gparam.dc_cur);

    if((current_ai < gparam.dc_cur) && (fabs( current_ai) >= fabs(i_3))){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE power loss ai:{0} > i3:{1}", current_ai, i_3);
        return ActionAfterFailure();
    }

    if(false == dcm.QueryChargeCurrentOut()||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        return ActionAfterFailure();
    }
    float i_dc_out = dcm.GetChargeCurrentOut();
    SPDLOG_TRACE("after query charge i_out:{0}  ai:{1}", i_dc_out, current_ai);
    i_diff = i_dc_out - current_ai;

    CapacityCheck::GetInstance().GetCheckInfo().r_k1 =fabs((v_bus - v_charge_out) / i_diff);
    SPDLOG_TRACE("measure i:{0}  v_bus:{1}  v_charge_out:{2}", current_ai, v_bus, v_charge_out);
    if(fabs(v_bus - v_charge_out) > 0.2||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE because of v_bus:{0} - v_charge_out:{1} > 0.2", v_bus, v_charge_out);
        return ActionAfterFailure();
    }else{
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "正常";
        CapacityCheck::GetInstance().Invalidate(0);
    }
    SPDLOG_TRACE("+++ close charge in");
    ret = dcm.CloseChargeIn();
    if(false == ret||  0 != AlarmManager::GetInstance().GetAlarmSize(ALARM_BAT_COMMUNICATION_EXCEPTION)){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE close charge in rsp null");
        return ActionAfterFailure();
    }
    SPDLOG_INFO("------------------------> state switch to D1");
    return CapCheckStates::D1;
}

//return the dst state
CapCheckStates StateK::Abort(uint8_t type){
    SPDLOG_INFO("++++++ recv abort");
    abort_ = type;
    return CapCheckStates::IDLE;
}

CapCheckStates StateK::GetState(){
    return CapCheckStates::K1K2;
}

void StateK::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};


void StateK::Clear(){

}

void StateK::Reset(){
}

CapCheckStates StateK::ActionAfterFailure(){
    SPDLOG_INFO("------------------> K1K2 -> IDLE check failed");
    if(CapacityCheck::GetInstance().GetCheckInfo().time_start > 0){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        // CapacityCheck::GetInstance().GetCheckInfo().check_failed_str = CapCheckFailedName[CapCheckFailed::SELF_CHECK_FAILED];
        time_t now = time(NULL);
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = now;
    }
    CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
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
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::SELF_CHECK_FAILED);
    CapacityCheck::GetInstance().Invalidate(0);
    CapacityCheck::GetInstance().ConsCompleteEvent();
    return CapCheckStates::IDLE;
}

CapCheckStates StateK::AbortAction(){
    SPDLOG_INFO("------------------> K1K2 -> IDLE abort is true");
    // CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::USER_STOP;
    // CapacityCheck::GetInstance().GetCheckInfo().check_failed_str = CapCheckFailedName[CapCheckFailed::USER_STOP];
    time_t now = time(NULL);
    if(CapacityCheck::GetInstance().GetCheckInfo().time_start > 0){
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = now;
    }
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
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
    CapacityCheck::GetInstance().Invalidate(0);
    CapacityCheck::GetInstance().ConsCompleteEvent();
    abort_ = 0;
    return CapCheckStates::IDLE;
}

void StateK::ExitAction(){
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
}
void StateK::SetGroupNo(int gno){
;
}

}
}