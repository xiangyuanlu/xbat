#include "Capacity/State/StateDischarge.h"
#include "Capacity/CapacityCheck.h"
#include <G3000Manager.h>

namespace Xbat {
namespace Capacity {


CapCheckStates StateDischarge::Do(){
    time_t tm_start = time(NULL);
    time_t tm_i_last = time(NULL);
    time_t tm_last = time(NULL);
    auto &dcm = DcManager::GetInstance();
    dcm.SwitchRoom(4);
    SPDLOG_TRACE("root switch to 4");
    int gno = CapacityCheck::GetInstance().GetGroupNo();

    CheckParam c_param =  CapacityCheck::GetInstance().GetParam(gno);
    float i_dis = c_param.i_discharge;
    float i_next = i_dis;
    float c_dis = 0;    //已放电容量
    int  tm_discharge = 0;   //已放电时间
    GroupManager& grp_mgr = GroupManager::GetInstance();
    G3000Manager& g3000_mgr = G3000Manager::GetInstance();
    SPDLOG_INFO("discharge_begin tm_start:{0}  tm_discharge:{1}", tm_start, tm_discharge);

    float v_bus = dcm.GetDischargeVolOut();
    SPDLOG_INFO("+++ after query discharge vol out as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    //开始计算放电时间
    CapacityCheck::GetInstance().GetCheckInfo().time_start = time(NULL);;
    CapacityCheck::GetInstance().Invalidate(0);
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_DISCHARGE;
    std::this_thread::sleep_for(100ms);
DebugStep();
    SPDLOG_INFO("+++ set discharge out i:{0}", i_next);
    bool ret = dcm.SetDischargeCurrentOut(i_next);
    if(false == ret){
        SPDLOG_INFO("set discharge out return false jump to dile");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(1000ms);
    SPDLOG_INFO("+++ set discharge out vol:{0}", v_bus + 1);
    ret = dcm.SetDischargeVolOut(v_bus + 1);
    if(false == ret){
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(20000ms);

    tm_start = time(NULL);
    time_t tm_end = tm_start;
    while (true){
        //after set 100
        if(true == abort_){
            SPDLOG_INFO("abort receive");
            ActionAfterFailure(); 
            return CapCheckStates::IDLE;
        }
DebugStep();
        tm_end = time(NULL);
        float current_ai = Tool::MeasureCurrentAi(gno);
        float last_ai = current_ai;
        //电流不足
        if( current_ai > -i_dis +1){
            if(tm_end - tm_start > 30){
                SPDLOG_INFO("current_ai > -i_dis +1 more than 30 seconds");
                ActionAfterFailure();
                return CapCheckStates::IDLE;                
            }
            i_next = i_next + 1;
            SPDLOG_INFO("+++ set discharge out because i_dest:{0} i_nxt:{1} current_ai:{3}",i_dis, i_next, current_ai);
            ret = dcm.SetDischargeCurrentOut(i_next);
            if(false == ret){
                SPDLOG_INFO("set SetDischargeCurrentOut out return false jump to dile");
                ActionAfterFailure();
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(2000ms);
        }else if( current_ai < -i_dis -1) {
            if(tm_end - tm_start > 30){
                SPDLOG_INFO("current_ai > -i_dis +1 more than 30 seconds");
                ActionAfterFailure();
                return CapCheckStates::IDLE;                
            }
            i_next = i_next - 1;
            SPDLOG_INFO("+++ set discharge out because i_dest:{0} i_nxt:{1} current_ai:{3}",i_dis, i_next, current_ai);
            ret = dcm.SetDischargeCurrentOut(i_next);
            if(false == ret){
                SPDLOG_INFO("set SetDischargeCurrentOut out return false jump to dile");
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::NO_RSP;
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(2000ms);
        }else{
            std::this_thread::sleep_for(1000ms);           
        }

DebugStep();
        current_ai = Tool::MeasureCurrentAi(gno);
        time_t tm_now = std::time(NULL);
        tm_discharge = tm_now - tm_start;
        CapacityCheck::GetInstance().GetCheckInfo().tm_dis = tm_discharge;
        CapacityCheck::GetInstance().Invalidate(0);
        // SPDLOG_INFO("discharge_check tm_start:{0}  tm_now:{1}  tm_discharge:{2}", tm_start,tm_now, tm_discharge);

        if(tm_discharge > c_param.time_discharge * 3600){
            SPDLOG_INFO("discharge time has been passed tm:{0} plan:{1}", tm_discharge, c_param.time_discharge);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::V_THRES_TOUCH;
            ActionAfterFailure();
            SPDLOG_INFO("------------------> DISCHARGE -> CHARGE 01 tm:{0} c_param.time_discharge:{1}", tm_discharge, c_param.time_discharge);
            return CapCheckStates::CAP_CHARGE;
        }

        float c_dis = (tm_now - tm_last) * current_ai;
        float all_dis = CapacityCheck::GetInstance().GetCheckInfo().volume_dis + fabs(c_dis)/3600.0f;
        CapacityCheck::GetInstance().GetCheckInfo().volume_dis = all_dis;
        CapacityCheck::GetInstance().Invalidate(0);
        if(all_dis > c_param.vol_discharge){
            SPDLOG_INFO("discharge volume has been passed dis:{0} plan:{1}", all_dis, c_param.vol_discharge);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::V_THRES_TOUCH;
            ActionAfterFailure();
            SPDLOG_INFO("------------------> DISCHARGE -> CHARGE 02 all_dis:{0} param_ds:{1}", all_dis, c_param.vol_discharge);
            return CapCheckStates::CAP_CHARGE;
        }
        tm_last = tm_now;
        // if(fabs (current_ai ) < i_dis * 0.9){
        //     if((tm_now - tm_i_last) > 60){
        //         SPDLOG_INFO("i too low i:{0}  i_dis:{1}", current_ai, i_dis);
        //         CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::CAP_I_WEAK;
        //         ActionAfterFailure();
        //         return CapCheckStates::IDLE;
        //     }
        // }else{
        //     tm_i_last = tm_now;
        // }
        bool ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            SPDLOG_INFO("+++ query temp return false, jump to idle");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        float temp = dcm.GetMaxTemp();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);


        auto group = grp_mgr.GetGroup(gno);
        float i_3 = 0;
        float i_3_last =i_3;
        if (nullptr != group ){
            auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max, t_min] = group->GetDataForCapCheck();
            //电池电压异常跌落
            if(v_level - v_min > 0.5){
                SPDLOG_INFO("bat v too less v_level:{0}  v_min:{1}", v_level, v_min);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::BAT_V_ILL;
                CapacityCheck::GetInstance().Invalidate(0);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            if(t_max - t_level > 5){
                SPDLOG_INFO("bat temp too high v_level:{0}  v_min:{1}", v_level, v_min);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::BAT_T_ILL;
                CapacityCheck::GetInstance().Invalidate(0);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            //xbus 通信告警
            auto &am = AlarmManager::GetInstance();
            if(0 != am.GetAlarmSize(AlarmType::ALARM_BAT_COMMUNICATION_EXCEPTION) ||
                0 != am.GetAlarmSize(AlarmType::ALARM_PORT_COMMUNICATION_EXCEPTION)){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
                CapacityCheck::GetInstance().Invalidate(0);
                SPDLOG_INFO("PreCheck failed, comm alarm size not zero");
                return CapCheckStates::CAP_CHARGE;
            }
            if(temp > 85){
                SPDLOG_INFO("temp over flow dc_tmp:{0}", temp);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::TEMP_OVERFLOW;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }

            ret_5 = dcm.QueryDischargeCurrentOut();
            if(false == ret_5){
                SPDLOG_INFO("+++ query temp return false, jump to idle");
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            float i_2 = dcm.GetDischargeCurrentOut();
            i_3 = group->GetGroupILoad();
            current_ai = Tool::MeasureCurrentAi(gno);
            SPDLOG_INFO("+++ query i_2:{0}  i_3:{1}  ai:{2}  i_dest:{3}", i_2, i_3,current_ai, i_dis);

        //市电掉电, 3A/s
        if(1 >= fabs(i_2 - i_3) && (current_ai - last_ai >= 3)){
            SPDLOG_INFO("power loss i_2:{0} i_3:{1}  ai:{2}  last_ai:{3}", i_2, i_3, current_ai, last_ai);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::POWER_LOSS;
            CapacityCheck::GetInstance().Invalidate(0);
            dcm.CloseDischargeOut();
            std::this_thread::sleep_for(100ms);
            dcm.CloseDischargeIn();
            Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
            std::this_thread::sleep_for(5ms);
            Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
            SPDLOG_INFO("+++ set DO1_OUT to 0");
            std::this_thread::sleep_for(5ms);
            Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
            return CapCheckStates::IDLE;
            //退回在线放电
        }
        //负载异常 3A/s
        if(i_3 - i_3_last > 3){ 
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::LOAD_ILL;
            CapacityCheck::GetInstance().Invalidate(0);
            SPDLOG_INFO("power loss i_2:{0} i_3:{1}  ai:{2}  last_ai:{3}", i_2, i_3, current_ai, last_ai);
            return CapCheckStates::CAP_CHARGE;
        }

        bool ret = dcm.QueryVoltageInDischarge();
        if(false == ret){
            SPDLOG_INFO("query discharge i in return null jump to idle");
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
        }
        float v_dis_in = dcm.GetDischargeVolIn();
        SPDLOG_INFO("+++ after query discharge vol in v_discharge_in:{}", v_dis_in);
        if(v_dis_in < 43.2){
            SPDLOG_INFO("v_bus too low v_bus:{0}", v_bus);
            //todo "组电压达到截止电压"
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::LOAD_ILL;
            CapacityCheck::GetInstance().Invalidate(0);
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }


        time_t tm_now = std::time(NULL);
        if(fabs (current_ai ) < i_dis * 0.9){
            if((tm_now - tm_i_last) > 60){
                SPDLOG_INFO("i too low i:{0}  i_dis:{1}", current_ai, i_dis);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::CAP_I_WEAK;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
        }else{
            tm_i_last = tm_now;
        }
            //todo 添加12v
            if(v_min < 1.8 || v_min < c_param.v_bat_thr){
                SPDLOG_INFO("bat v_min too small v_min:{0}", v_min);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            //todo 
            if(t_max > 85 || t_max > c_param.t_bat_thr){
                SPDLOG_INFO("bat temp too high v_level:{0}  v_min:{1}", v_level, v_min);
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            // if(r_max > c_param.t_bat_thr){
            //     SPDLOG_INFO("bat temp too high v_level:{0}  v_min:{1}", v_level, v_min);
            //     ActionAfterFailure();
            //     return CapCheckStates::IDLE;
            // }

        }else{
            SPDLOG_INFO("group is null ptr no:{0}", gno);
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
DebugStep();



        ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            SPDLOG_INFO("+++ query temp return false, jump to idle");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        temp = dcm.GetMaxTemp();
        if(temp > 85){
            return CapCheckStates::CAP_CHARGE;
        }
        auto [t1_v, t2_v, relay_sts] = g3000_mgr.GetEnvData();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);
        if(t1_v > 45 || t2_v > 45){
            SPDLOG_INFO("temp over flow dc_tmp:{0}  t1:{1}  t2:{2}", temp, t1_v, t2_v);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::TEMP_OVERFLOW;
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }


        SPDLOG_INFO("+++ query discharge vol out");
        ret = dcm.QueryVoltageOutDischarge();
        if(false == ret){
            SPDLOG_INFO("query discharge vol out return null");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        //采集母线电压
        float v_bus = dcm.GetDischargeVolOut();
        SPDLOG_INFO("+++ after query discharge vol out as v_bus:{0}", v_bus);
        CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
        CapacityCheck::GetInstance().Invalidate(0);
        if(v_bus < 43.2){
            SPDLOG_INFO("v_bus too low v_bus:{0}", v_bus);
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }

        //todo放电核容时长达到
        //todo 紧急停止按钮 读DI1

DebugStep();




    }
    SPDLOG_INFO("------------> state switch to CAP_CHARGE");
    ActionAfterFailure();
    return CapCheckStates::CAP_CHARGE;
}


bool StateDischarge::ThresCheck(){
    return true;
}


void StateDischarge::ActionAfterFailure(){
    auto &dcm = DcManager::GetInstance();
    dcm.CloseDischargeOut();
    std::this_thread::sleep_for(100ms);
    dcm.CloseDischargeIn();
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
    CapacityCheck::GetInstance().Invalidate(0);
}

CapCheckStates StateDischarge::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateDischarge::GetState(){
    return CapCheckStates::IDLE;
}

void StateDischarge::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateDischarge::Clear(){
}

void StateDischarge::Reset(){
}

}
}