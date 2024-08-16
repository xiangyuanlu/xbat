#include "Capacity/State/StateDischarge.h"
#include "Capacity/CapacityCheck.h"
#include <G3000Manager.h>

namespace Xbat {
namespace Capacity {


CapCheckStates StateDischarge::Do(){
    SPDLOG_INFO("--------------------------------start Discharge---");

    time_t tm_start = time(NULL);
    time_t tm_i_less_last = time(NULL);
    time_t tm_cap_last = time(NULL);        //积分计算容量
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

    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr == group){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        CapacityCheck::GetInstance().Invalidate(0);
        ActionAfterFailure();
        SPDLOG_ERROR("group get nullptr group_no:{0}", gno);
        return CapCheckStates::CAP_CHARGE;
    }

    float v_bus = dcm.GetDischargeVolOut();
    SPDLOG_INFO("after query discharge vol out as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    //开始计算放电时间
    // CapacityCheck::GetInstance().GetCheckInfo().time_start = time(NULL);
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_DISCHARGE;
    CapacityCheck::GetInstance().GetCheckInfo().tm_dis = 0;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);
    
    DebugStep();
    SPDLOG_INFO("+++ set discharge out i:{0}", i_next);
    bool ret = dcm.SetDischargeCurrentOut(i_next);
    if(false == ret){
        SPDLOG_ERROR("------------------> Discharge -> charge set charge out i rsp null");
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        ActionAfterFailure();
        return CapCheckStates::CAP_CHARGE;
    }

    std::this_thread::sleep_for(1000ms);
    SPDLOG_INFO("+++ set discharge out vol:{0}", v_bus + 1);
    ret = dcm.SetDischargeVolOut(v_bus + 1);
    if(false == ret){
        SPDLOG_INFO("set discharge out vol return false jump to charge wait");
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
        ActionAfterFailure();
        return CapCheckStates::CAP_CHARGE;
    }
    // std::this_thread::sleep_for(20000ms);
    for (int i = 0; i < 5; i++){ 
        bool ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query temp rsp null");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
        }
        float temp = dcm.GetMaxTemp();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().GetCheckInfo().tm_dis = time(NULL) - tm_start;
        CapacityCheck::GetInstance().Invalidate(0);
        SPDLOG_TRACE("after query dc temp max:{0}", temp);
        std::this_thread::sleep_for(4000ms);
        if(true == abort_){
            return AbortAction();
        }
    }

    auto ginfo = group->GetGroupInfo();
    float v_std = ginfo.std_vol;
    float r_base = ginfo.ir_bm;

//30s恒流
    time_t tm_i_b = time(NULL);
    time_t tm_i_e = time(NULL);
    //用于判断市电掉电的时间
    time_t tm_i_drop_b = time(NULL);
    time_t tm_i_drop_e = time(NULL);
    while (true){
        //after set 100
        if(true == abort_){
            SPDLOG_INFO("abort receive");
            return AbortAction(); 
        }
DebugStep();
        float current_ai = Tool::MeasureCurrentAi(gno);
        time_t tm_now = std::time(NULL);
        float c_dis = (tm_now - tm_cap_last) * current_ai;
        tm_cap_last = tm_now;
        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;
        float all_dis = CapacityCheck::GetInstance().GetCheckInfo().volume_dis + fabs(c_dis);
        CapacityCheck::GetInstance().GetCheckInfo().volume_dis = all_dis;
        CapacityCheck::GetInstance().GetCheckInfo().tm_dis = tm_discharge;
        CapacityCheck::GetInstance().Invalidate(0);
        float last_ai = current_ai;

        float i_3 = group->GetGroupILoad();
        float i_3_last = i_3;
        tm_i_drop_b = time(NULL);

        //电流不足
        if( current_ai > -i_dis +1){
            if(tm_i_e - tm_i_b > 30){
                SPDLOG_INFO("current_ai > -i_dis +1 more than 30 seconds");
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::I_WAVE;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;                
            }
            i_next = i_next + 1;
            SPDLOG_INFO("+++ set discharge out because i_dest:{0} i_nxt:{1} current_ai:{3}",i_dis, i_next, current_ai);
            ret = dcm.SetDischargeCurrentOut(i_next);
            if(false == ret){
                SPDLOG_INFO("set SetDischargeCurrentOut out return false jump to charge wait");
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            std::this_thread::sleep_for(2000ms);
        }else if( current_ai < -i_dis -1) {
            if(tm_i_e - tm_i_b > 30){
                SPDLOG_INFO("current_ai > -i_dis +1 more than 30 seconds");
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::I_WAVE;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;                
            }
            i_next = i_next - 1;
            SPDLOG_INFO("+++ set discharge out because i_dest:{0} i_nxt:{1} current_ai:{3}",i_dis, i_next, current_ai);
            ret = dcm.SetDischargeCurrentOut(i_next);
            if(false == ret){
                SPDLOG_INFO("set SetDischargeCurrentOut out return false jump to dile");
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            std::this_thread::sleep_for(2000ms);
        }else{
            tm_i_e = tm_i_b;
            std::this_thread::sleep_for(1000ms);           
        }

DebugStep();
        current_ai = Tool::MeasureCurrentAi(gno);
        tm_now = std::time(NULL);
        tm_discharge = tm_now - tm_start;
        c_dis = (tm_now - tm_cap_last) * current_ai;
        tm_cap_last = tm_now;
        all_dis = CapacityCheck::GetInstance().GetCheckInfo().volume_dis + fabs(c_dis);
        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().volume_dis = all_dis;
        CapacityCheck::GetInstance().GetCheckInfo().tm_dis = tm_discharge;
        CapacityCheck::GetInstance().Invalidate(0);
        // SPDLOG_INFO("discharge_check tm_start:{0}  tm_now:{1}  tm_discharge:{2}", tm_start,tm_now, tm_discharge);

        if(tm_discharge > c_param.time_discharge * 3600){
            SPDLOG_INFO("discharge time has been passed tm:{0} plan:{1}", tm_discharge, c_param.time_discharge);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::DIS_TIME_ARRIVE;
            ActionAfterFailure();
            SPDLOG_INFO("------------------> DISCHARGE -> CHARGE 01 tm:{0} c_param.time_discharge:{1}", tm_discharge, c_param.time_discharge);
            return CapCheckStates::CAP_CHARGE;
        }

        if(all_dis > c_param.vol_discharge * 3600){
        // if(all_dis > c_param.vol_discharge ){
            SPDLOG_INFO("discharge volume has been passed dis:{0} plan:{1}", all_dis, c_param.vol_discharge);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::DIS_VOLUME_ARRIVE;
            ActionAfterFailure();
            SPDLOG_INFO("------------------> DISCHARGE -> CHARGE 02 all_dis:{0} param_ds:{1}", all_dis, c_param.vol_discharge);
            return CapCheckStates::CAP_CHARGE;
        }

        bool ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            SPDLOG_INFO("+++ query temp return false, jump to idle");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
        }
        float temp = dcm.GetMaxTemp();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);

            auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max, t_min, r_max] = group->GetDataForCapCheck();
            //电池电压异常跌落
            if(v_level - v_min > 0.5){
                SPDLOG_INFO("bat v too less v_level:{0}  v_min:{1}", v_level, v_min);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::BAT_V_ILL;
                CapacityCheck::GetInstance().Invalidate(0);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            if(t_max - t_level > 5){
                SPDLOG_INFO("bat temp too high t_max:{0}  t_level:{1}", t_max, t_level);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::BAT_T_ILL;
                CapacityCheck::GetInstance().Invalidate(0);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            //xbus 通信告警
            auto &am = AlarmManager::GetInstance();
            if(0 != am.GetAlarmSize(AlarmType::ALARM_BAT_COMMUNICATION_EXCEPTION) ||
                0 != am.GetAlarmSize(AlarmType::ALARM_PORT_COMMUNICATION_EXCEPTION)){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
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
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            float i_2 = dcm.GetDischargeCurrentOut();
            i_3 = group->GetGroupILoad();
            current_ai = Tool::MeasureCurrentAi(gno);

        tm_now = std::time(NULL);
        tm_discharge = tm_now - tm_start;
        c_dis = (tm_now - tm_cap_last) * current_ai;
        tm_cap_last = tm_now;
        all_dis = CapacityCheck::GetInstance().GetCheckInfo().volume_dis + fabs(c_dis);
        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;

        CapacityCheck::GetInstance().GetCheckInfo().volume_dis = all_dis;
        CapacityCheck::GetInstance().GetCheckInfo().tm_dis = tm_discharge;
        CapacityCheck::GetInstance().Invalidate(0);


        tm_i_drop_e = time(NULL);
        SPDLOG_INFO("+++ query i_2:{0}  i_3:{1}  ai:{2}  i_dest:{3} ", i_2, i_3,current_ai, i_dis);

        //市电掉电, 3A/s
        if(1 >= fabs(i_2 - i_3) && (((current_ai - last_ai)/(tm_i_drop_e - tm_i_drop_b)) >= 3)){
            SPDLOG_INFO("power loss i_2:{0} i_3:{1}  ai:{2}  last_ai:{3}  t_len:{4}", i_2, i_3, current_ai, last_ai, tm_i_drop_e - tm_i_drop_b);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::POWER_LOSS;
                RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::POWER_LOSS);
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
        if(((i_3 - i_3_last)/(tm_i_drop_e - tm_i_drop_b)) > 3){ 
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

        auto soh_update = [&](){
            CapacityCheck::GetInstance().GetCheckInfo().volume_dis ;
            int soh_tmp =(int) (CapacityCheck::GetInstance().GetCheckInfo().volume_dis / CapacityCheck::GetInstance().GetCheckInfo().volume * 100);
            CapacityCheck::GetInstance().GetCheckInfo().soh = soh_tmp;
            auto& configGroup = Config::ConfigGroup::GetInstance();
            configGroup.SetCapSoh(gno, soh_tmp);
        };

        float v_dis_in = dcm.GetDischargeVolIn();
        SPDLOG_INFO("+++ after query discharge vol in v_discharge_in:{}", v_dis_in);
        if(v_dis_in < 43.2){
            SPDLOG_INFO("v_bus too low v_bus:{0}", v_bus);
            //todo "组电压达到截止电压"
            soh_update();
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::V_BOTTOM;
            CapacityCheck::GetInstance().Invalidate(0);
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
        }

        tm_now = std::time(NULL);
        if(fabs (current_ai ) < i_dis * 0.9){
            if((tm_now - tm_i_less_last) > 60){
                SPDLOG_INFO("i too low i:{0}  i_dis:{1}", current_ai, i_dis);
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::CAP_I_WEAK;
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
        }else{
            tm_i_less_last = tm_now;
        }
        
            float v_bottom = v_std > 6 ? 10.8 : 1.8;
            //todo 添加12v
            if(v_min < v_bottom ||v_min < c_param.v_bat_thr){
                soh_update();
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::V_BOTTOM;
                SPDLOG_INFO(" --> CAP_CHARGE bat v_min too small v_min:{0}  thr:{1}  bottom:{2}", v_min, c_param.v_bat_thr, v_bottom);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            if(t_max > 85 || t_max > c_param.t_bat_thr){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::BAT_T_ILL;
                SPDLOG_INFO("--> CAP_CHARGE bat temp overflow t_max:{0}  t_thr:{1}", t_max, c_param.t_bat_thr);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;
            }
            if(r_max  > r_base * 1.5){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::BAT_R_ILL;
                SPDLOG_INFO("--> CAP_CHARGE bat r_max:{0} > 1.5 * r_base:{1}", r_max, r_base);
                ActionAfterFailure();
                return CapCheckStates::CAP_CHARGE;      
            }

DebugStep();

        ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            SPDLOG_INFO("+++ query temp return false, jump to CAP_CHARGE");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
        }
        temp = dcm.GetMaxTemp();
        if(temp > 85){
            return CapCheckStates::CAP_CHARGE;
        }
        auto [t1_v, t2_v, relay_sts] = g3000_mgr.GetEnvData();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        //update with v_bus
        // CapacityCheck::GetInstance().Invalidate(0);
        if(t1_v > 45 || t2_v > 45){
            SPDLOG_INFO("temp over flow dc_tmp:{0}  t1:{1}  t2:{2}", temp, t1_v, t2_v);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::EVN_TEMP_ILL;
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
        }


        SPDLOG_INFO("+++ query discharge vol out");
        ret = dcm.QueryVoltageOutDischarge();
        if(false == ret){
            SPDLOG_INFO("query discharge vol out return null");
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SOUTH_ERROR;
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
        }
        //采集母线电压
        float v_bus = dcm.GetDischargeVolOut();
        SPDLOG_INFO("+++ after query discharge vol out as v_bus:{0}", v_bus);
        CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
        CapacityCheck::GetInstance().Invalidate(0);
        if(v_bus < 43.2){
            SPDLOG_INFO("v_bus too low v_bus:{0}", v_bus);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::V_BUS_ILL;
            ActionAfterFailure();
            return CapCheckStates::CAP_CHARGE;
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
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().Invalidate(0);

    RecordManager::GetInstance().RecordComplete(time(NULL), CapacityCheck::GetInstance().GetCheckInfo().check_failed);
    CapacityCheck::GetInstance().ConsCompleteEvent();
    // RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::SELF_CHECK_FAILED);
}

CapCheckStates StateDischarge::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateDischarge::GetState(){
    return CapCheckStates::CAP_CHARGE;
}

void StateDischarge::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateDischarge::Clear(){
}

void StateDischarge::Reset(){
}

CapCheckStates StateDischarge::AbortAction(){
    abort_ = false;
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);;
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_CHARGE;
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().Invalidate(0);
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::USER_STOP);
    CapacityCheck::GetInstance().ConsCompleteEvent();

    return CapCheckStates::CAP_CHARGE;
}


}
}