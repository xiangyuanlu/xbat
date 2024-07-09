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
    CapacityCheck::GetInstance().Invalidate(0);

DebugStep();

    SPDLOG_INFO("+++ set discharge out vol:{0}", v_bus + 1);
    auto ret = dcm.SetDischargeVolOut(v_bus + 1);
    if(false == ret){
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
DebugStep();

    SPDLOG_INFO("+++ set discharge out i:{0}", i_next);
    ret = dcm.SetDischargeCurrentOut(i_next);
    if(false == ret){
        SPDLOG_INFO("set discharge out return false jump to dile");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(20000ms);

    while (true){
        //after set 100
        if(true == abort_){
            SPDLOG_INFO("abort receive");
            ActionAfterFailure(); 
            return CapCheckStates::IDLE;
        }
DebugStep();

        float current_ai = Tool::MeasureCurrentAi(gno);
        //电流不足
        if( current_ai > -i_dis +1){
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
        if(fabs (current_ai ) < i_dis * 0.9){
            if((tm_now - tm_i_last) > 60){
                SPDLOG_INFO("i too low i:{0}  i_dis:{1}", current_ai, i_dis);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::CAP_I_WEAK;
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
        }else{
            tm_i_last = tm_now;
        }

        auto group = grp_mgr.GetGroup(gno);
        float i_3 = 0;
        if (nullptr != group ){
            auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_max] = group->GetDataForCapCheck();
            if(v_level - v_min > 0.5){
                SPDLOG_INFO("bat v too less v_level:{0}  v_min:{1}", v_level, v_min);
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            if(v_min < 1.8 || v_min < c_param.v_bat_thr){
                SPDLOG_INFO("bat v_min too small v_min:{0}", v_min);
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            if(t_max - t_level > 5){
                SPDLOG_INFO("bat temp too high v_level:{0}  v_min:{1}", v_level, v_min);
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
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

        SPDLOG_INFO("+++ query discharge i out");
        bool ret = dcm.QueryDischargeCurrentOut();
        if(false == ret){
            SPDLOG_INFO("query discharge i out return null jump to idle");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        //输出电流
        float i_2 = dcm.GetDischargeCurrentOut();
        //市电掉电
        // if(i_2 < i_dis){
        //     SPDLOG_INFO("i_2 too small i_2:{0} i_dis:{1}", i_2, i_dis);
        //     ActionAfterFailure();
        //     return CapCheckStates::IDLE;
        // }
        i_3 = group->GetGroupILoad();
        SPDLOG_INFO("+++ query i_2:{0}  i_3:{1}  i_dest:{2}", i_2, i_3, i_dis);

        if(fabs(i_3) < i_dis){ 
            SPDLOG_INFO("power loss i_3 < i_dest  i_3:{0} i_dest:{1}", i_3, i_dis);
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }

        bool ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            SPDLOG_INFO("+++ query temp return false, jump to idle");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        float temp = dcm.GetMaxTemp();
        auto [t1_v, t2_v, relay_sts] = g3000_mgr.GetEnvData();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);
        if(temp > 85 || t1_v > 45 || t2_v > 45){
            SPDLOG_INFO("temp over flow dc_tmp:{0}  t1:{1}  t2:{2}", temp, t1_v, t2_v);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::TEMP_OVERFLOW;
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
DebugStep();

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


    }
    SPDLOG_INFO("------------> state switch to CAP_CHARGE");
    ActionAfterFailure();
    return CapCheckStates::CAP_CHARGE;
}


bool StateDischarge::ThresCheck(){
    return true;
}


void StateDischarge::ActionAfterFailure(){
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);
    SPDLOG_INFO("+++ set DO1_OUT to 1");
    std::this_thread::sleep_for(1000ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    auto &dcm = DcManager::GetInstance();
    dcm.CloseDischargeIn();
    dcm.CloseDischargeOut();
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