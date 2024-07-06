#include "Capacity/State/StateK.h"
#include "Capacity/CapacityCheck.h"
#include "G3000Manager.h"

namespace Xbat {
namespace Capacity {

//??KDO失败了怎么办?cap会继续调用do的
CapCheckStates StateK::Do(){
    auto &dcm = DcManager::GetInstance();
    dcm.SwitchRoom(0);
    SPDLOG_TRACE("root switch to 0");
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    time_t tm_start = std::time(nullptr);
    CapacityCheck::GetInstance().GetCheckInfo().check_status = CapCheckStates::K1K2;
    CapacityCheck::GetInstance().GetCheckInfo().status_str = CapCheckStatusName[CapCheckStates::K1K2];
    CapacityCheck::GetInstance().GetCheckInfo().k1_status = "闭合";
    CapacityCheck::GetInstance().GetCheckInfo().time_start = tm_start;
    CapacityCheck::GetInstance().GetCheckInfo().volume_dis = 0;
    CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "-";

    auto [t1,t2,xx] = G3000Manager::GetInstance().GetEnvData();
    float t_env_level = (t1+t2)/2;
    if(t_env_level < 5 || t_env_level > 45){
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 00 env_temp illegal t1:{0} t2:{1}", t1, t2);
        return CapCheckStates::IDLE;
    }

    auto group = GroupManager::GetInstance().GetGroup(gno);
    if (nullptr != group ){
        auto[std_cap, gi, gv, v_min, t_max, v_level, t_level, r_rate_max] = group->GetDataForCapCheck();
        if (gv < 43.2 || gi > 5){
            SPDLOG_INFO("k1k2 check v_group failed gv < 43.2 :{0}", gv);
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
            CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
            CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
            SPDLOG_ERROR("------------------> K1K2 -> IDLE 01 group_v < 43.2");
            return CapCheckStates::IDLE;
        }
        if(t_max > t_env_level + 5){
            SPDLOG_ERROR("------------------> K1K2 -> IDLE 010 bat temp illegal t_max:{0} t_env:{1}", t_max, t_env_level);
            return CapCheckStates::IDLE;
        }
        SPDLOG_TRACE("r_rate_max :{0}", r_rate_max);

        float i_3 = group->GetGroupILoad();
        float i_1 = i_3 - gi;
        SPDLOG_TRACE("----pro check group_i:{0} i_3:{1}", gi, i_3);
        if(i_1 < 0 || i_1 == 0){
            SPDLOG_ERROR("------------------> K1K2 -> IDLE 011 i1 <= 0 group_i:{0} i_3:{1}", gi, i_3);
            return CapCheckStates::IDLE;
        }

    }else{
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 02 group:{0} get null", gno);
        return CapCheckStates::IDLE;
    }
    dcm.SwitchRoom(1);
    SPDLOG_TRACE("root switch to 1");

    //???k1默认是开开始关
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    //close
    // bool ret_1 = dcm.CloseChargeIn();
    // bool ret_2 = dcm.CloseDischargeIn();
    // bool ret_3 = dcm.CloseChargeOut();
    // bool ret_4 = dcm.CloseDischargeOut();
    bool ret_5 = dcm.QueryTemp();
    // if(false == ret_1 || false == ret_2 || false == ret_3 || false == ret_4 || false == ret_5){
    if(false == ret_5){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 03 rsp null");
        return CapCheckStates::IDLE;
    }
    float temp = dcm.GetMaxTemp();
    CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
    SPDLOG_TRACE("query temp max:{0}", temp);

    bool ret = dcm.QueryVoltageInCharge();
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 04 rsp null");
        return CapCheckStates::IDLE;
    }
    //采集母线电压
    float v_bus = dcm.GetChargeVolIn();
    SPDLOG_TRACE("after query charge vol in as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    if (v_bus > 58.5 || v_bus < 43.2){
        SPDLOG_INFO("k1k2 check v_bus failed :{0}", v_bus);
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 05 v_bus out of range [43.2, 58.5]");
        return CapCheckStates::IDLE;
    }

    ret = dcm.QueryVoltageOutCharge();

    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 06 rsp null");
        return CapCheckStates::IDLE;
    }

    float v_charge_out = dcm.GetChargeVolOut();
    SPDLOG_TRACE("+++ set charge out v_bus+1 vol:{0}", v_bus + 1);
    ret = dcm.SetChargeVolOut(v_bus + 1);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 07 rsp null");
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(100ms);

    // //???采集电池组电流
    // float current_ai = Tool::MeasureCurrentAi(gno);
    // CapacityCheck::GetInstance().GetCheckInfo().i_k1 = dcm.GetChargeVolIn();
    // CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;

    SPDLOG_TRACE("+++ set charge out default v_bus+1 vol:{0}", v_bus + 1);
    ret = dcm.SetChargeVolOutDefault(v_bus + 1);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 08 rsp null");
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(100ms);

    //20A恒流输出
    SPDLOG_TRACE("+++ set charge out default i:{0}", 20);
    ret = dcm.SetChargeCurrentOutDefault(20);
    if(false == ret){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 08 rsp null");
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(100ms);

    ret_5 = dcm.QueryTemp();
    //20A恒流输出
    SPDLOG_TRACE("+++ set charge out i:{0}", 20);
    ret = dcm.SetChargeCurrentOut(20);
    if(false == ret || false == ret_5){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 10 rsp null");
        return CapCheckStates::IDLE;
    }

    SPDLOG_TRACE("+++ open charge in & out");
    if(false == dcm.OpenChargeIn() || false == dcm.OpenChargeOut()){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 11 rsp null");
        return CapCheckStates::IDLE;
    }

    std::this_thread::sleep_for(2000ms);

    time_t tm_emd = std::time(nullptr);
    //30
    while (tm_emd -tm_start < 30){
        tm_emd = std::time(nullptr);
        float current_ai = Tool::MeasureCurrentAi(gno);

        if(false == dcm.QueryChargeCurrentOut()){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
            CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
            CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
            SPDLOG_ERROR("------------------> K1K2 -> IDLE 12 rsp null");
            return CapCheckStates::IDLE;
        }
        float i_dc_out = dcm.GetChargeCurrentOut();
        float i_diff = i_dc_out - current_ai;
        //current = 2A

        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().i_k1 = i_diff;

        ret = dcm.QueryVoltageInCharge();
        if(false == ret){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
            CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
            CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
            SPDLOG_ERROR("------------------> K1K2 -> IDLE 13 rsp null");
            return CapCheckStates::IDLE;
        }
        v_bus = dcm.GetChargeVolIn();
        ret_5 = dcm.QueryTemp();
        ret = dcm.QueryVoltageOutCharge();
        if(false == ret || false == ret_5){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
            CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
            CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
            SPDLOG_ERROR("------------------> K1K2 -> IDLE 14 rsp null");
            return CapCheckStates::IDLE;
        }

        v_charge_out = dcm.GetChargeVolOut();

        CapacityCheck::GetInstance().GetCheckInfo().r_k1 =fabs((v_bus - v_charge_out) / i_diff);
        SPDLOG_TRACE("measure i:{0}  i_charge_out:{1}  v_bus:{2}  v_charge_out:{3}", current_ai, i_dc_out, v_bus, v_charge_out);

        if(i_diff < 19){
            //通过k1的电流为20A
            SPDLOG_TRACE("+++ set charge out 20+ai to:{0}", 20+current_ai);
            ret = dcm.SetChargeCurrentOut(20 + current_ai);
            if(false == ret || false == ret_5){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
                CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
                CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
                SPDLOG_ERROR("------------------> K1K2 -> IDLE 15 rsp null");
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(1000ms);
        }else{
            std::this_thread::sleep_for(1000ms);
        }
    }

    if(fabs(v_bus - v_charge_out) > 0.1){
        CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
        CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
        SPDLOG_ERROR("------------------> K1K2 -> IDLE 16 v_bus:{0} - v_charge_out:{1} > 0.1");
        return CapCheckStates::IDLE;
    }else{
        CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "正常";
    }
    SPDLOG_ERROR("------------------------> state switch to D1");

    return CapCheckStates::D1;
}

CapCheckStates StateK::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateK::GetState(){
    return CapCheckStates::IDLE;
}

void StateK::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};


void StateK::Clear(){

}

void StateK::Reset(){
}

}
}


// void DCDCManager::MeasureK1K2(int gno){
//     SPDLOG_ERROR("-------------------------------- start MeasureK1K2 gno:{0}" ,gno);
//     RoomSwitch(1);
//     SPDLOG_INFO("--------------after switch room");
//     //todo
//     auto ResetFun = [&](){
//         cap_check_info.check_failed = SELF_FAILED;
//         cap_check_info.check_failed_str = CapCheckFailedName[SELF_FAILED];
//         cap_check_info.alarm_k1 = "异常";
//     };

//     std::this_thread::sleep_for(1000ms);
//     group_no = gno;
//     cap_check_info.check_status = CAP_PRE_CHECK;
//     cap_check_info.status = CapCheckStatusName[CAP_PRE_CHECK];
//     cap_check_info.check_failed = NO_FAILED;
//     cap_check_info.check_failed_str = CapCheckFailedName[NO_FAILED];
//     GetCheckInfo(gno);  //先更新
//     time_t tm_start = std::time(nullptr);
//     cap_check_info.time_start = tm_start;
//     Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
//     std::this_thread::sleep_for(5ms);
//     Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);    //k1 闭合
//     SPDLOG_INFO("+++ set DO1_OUT to 0");
//     cap_check_info.k1_status = "闭合";
//     std::this_thread::sleep_for(5ms);
//     Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

//     cap_check_info.alarm_k1 = "正常";
//     auto req = CloseChargeDCDC();
//     if(nullptr == req){
//         ResetFun();
//         SPDLOG_ERROR("alarm_k1 CloseChargeDCDC req nullptr!!!");
//         return;
//     }
//     auto rsp = req->Wait(TIMEOUT_100);  //D1异常
//     if(nullptr == rsp){
//         ResetFun();
//         SPDLOG_ERROR("alarm_k1 CloseChargeDCDC return nullptr!!!");
//         return;
//     }
//     rsp = nullptr;
//     //no discharge dcdc now
//     req = CloseDischargeDCDC();
//     if(nullptr == req){
//         ResetFun();
//         SPDLOG_ERROR("alarm_k1 CloseDischargeDCDC req nullptr!!!");
//         return;
//     }
//     rsp = req->Wait(TIMEOUT_100);  //D1异常
//     if(nullptr == rsp){
//         ResetFun();
//         SPDLOG_ERROR("alarm_k1 QueryVoltageInCharge return nullptr!!!");
//         return;
//     }
//     rsp = nullptr;

//     req = QueryVoltageInCharge();
//     if(nullptr == req){
//         SPDLOG_ERROR("alarm_k1 QueryVoltageInCharge req nullptr!!!");
//         ResetFun();
//         return;
//     }
//     cap_check_info.v_bus = GetVoltageInCharge();

//     rsp = req->Wait(TIMEOUT_100);  //D1异常
//     if(nullptr == rsp){
//         SPDLOG_ERROR("alarm_k1 QueryVoltageInCharge return nullptr!!!");
//         ResetFun();
//         return;
//     }
//     float current_ai = Tool::MeasureCurrentAi(gno);
//     cap_check_info.i_k1 = current_ai;
//     cap_check_info.i_group = current_ai;

//   GroupManager& grp_mgr = GroupManager::GetInstance();
//   auto group = grp_mgr.GetGroup(gno);

//   if (nullptr != group ){
//     auto[std_cap, gi, gv, v_min, t_max, v_level, t_level] = group->GetDataForCapCheck();
//     SPDLOG_ERROR("++++++++++++ std_cap:{0}  i_g:{1}  v_g:{2}  cap_info_v:{3}", std_cap, gi, gv, cap_check_info.v_group);
//     cap_check_info.r_k1 = fabs((cap_check_info.v_bus - cap_check_info.v_group ) / current_ai);
//     if(fabs(cap_check_info.v_bus - cap_check_info.v_group) > 1.0f){
//         SPDLOG_ERROR("alarm_k1 error v_bus:{0}, v_group:{1}", cap_check_info.v_bus, cap_check_info.v_group);
//         ResetFun();
//     }
//   }else{
//     SPDLOG_ERROR("alarm_k1 error group null");
//     ResetFun();
//   }
// }