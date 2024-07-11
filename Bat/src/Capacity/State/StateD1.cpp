#include "Capacity/State/StateD1.h"
#include "Capacity/CapacityCheck.h"
namespace Xbat {
namespace Capacity {


CapCheckStates StateD1::Do(){
    time_t tm_start = time(NULL);
    auto &dcm = DcManager::GetInstance();
    dcm.SwitchRoom(2);
    SPDLOG_TRACE("root switch to 2");
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    CapacityCheck::GetInstance().GetCheckInfo().alarm_d1 = "-";
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_CHECK;

    //???k1默认是开开始关
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 1");
    std::this_thread::sleep_for(1000ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    //close
    // SPDLOG_INFO("+++ close charge & discharge in & out");
    // bool ret_1 = dcm.CloseChargeIn();
    // bool ret_3 = dcm.CloseChargeOut();
    bool ret_5 = dcm.QueryTemp();
    if(false == ret_5){
    // if(false == ret_5){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE 00 rsp null");
        return CapCheckStates::IDLE;
    }
    float temp = dcm.GetMaxTemp();
    CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    //20A恒流输出
    // SPDLOG_INFO("+++ set charge out i:{0}", 20);
    // bool ret = dcm.SetChargeCurrentOut(20);
    // if(false == ret){
    //     ActionAfterFailure();
    //     SPDLOG_ERROR("------------------> D1 -> IDLE 01 rsp null");
    //     return CapCheckStates::IDLE;
    // }

    // //20A恒流输出
    //  SPDLOG_INFO("+++ set charge out default i:{0}", 20);
    // ret = dcm.SetChargeCurrentOutDefault(20);
    // if(false == ret){
    //     ActionAfterFailure();
    //     SPDLOG_ERROR("------------------> D1 -> IDLE 02 rsp null");
    //     return CapCheckStates::IDLE;
    // }
    // std::this_thread::sleep_for(100ms);


    SPDLOG_INFO("+++ query charge vol in");
    bool ret = dcm.QueryVoltageInCharge();
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE 03 rsp null");
        return CapCheckStates::IDLE;
    }
    //采集母线电压
    float v_bus = dcm.GetChargeVolIn();
    SPDLOG_INFO("+++ after query charge vol in as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    SPDLOG_INFO("+++ set charge out i:{0}", 20);
    ret = dcm.SetChargeCurrentOut(20);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE 01 rsp null");
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(1000ms);

    // ret = dcm.QueryVoltageOutCharge();
    // if(false == ret){
    //     ActionAfterFailure();
    //     SPDLOG_ERROR("------------------> D1 -> IDLE 04 rsp null");
    //     return CapCheckStates::IDLE;
    // }

    // float v_charge_out = dcm.GetChargeVolOut();
    // SPDLOG_INFO("+++ set charge out vol:{0}", v_charge_out + 1);
    // ret = dcm.SetChargeVolOut(v_charge_out + 1);
    // if(false == ret){
    //     ActionAfterFailure();
    //     SPDLOG_ERROR("------------------> D1 -> IDLE 05 rsp null");
    //     return CapCheckStates::IDLE;
    // }

    // //???采集电池组电流
    // float current_ai = Tool::MeasureCurrentAi(gno);
    // CapacityCheck::GetInstance().GetCheckInfo().i_k1 = dcm.GetChargeVolIn();
    // CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;

    SPDLOG_INFO("+++ set charge out vol:{0}", v_bus + 1);
    ret = dcm.SetChargeVolOut(v_bus + 1);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE 06 rsp null");
        return CapCheckStates::IDLE;
    }
    std::this_thread::sleep_for(3000ms);

    SPDLOG_INFO("+++ open charge in & out");
    if(false == dcm.OpenChargeIn() || false == dcm.OpenChargeOut()){
        SPDLOG_ERROR("------------------> D1 -> IDLE 07 rsp null");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }

    std::this_thread::sleep_for(2000ms);

    time_t tm_emd = tm_start;
    //30
    while (tm_emd -tm_start < 30){
        tm_emd = std::time(nullptr);

        SPDLOG_INFO("+++ set charge out i:{0}", 20);
        bool ret = dcm.SetChargeCurrentOut(20);
        if(false == ret){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE 01 rsp null");
            return CapCheckStates::IDLE;
        }
        std::this_thread::sleep_for(1000ms);

        SPDLOG_INFO("+++ set charge out vol:{0}", v_bus + 1);
        ret = dcm.SetChargeVolOut(v_bus + 1);
        if(false == ret){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE 06 rsp null");
            return CapCheckStates::IDLE;
        }
        std::this_thread::sleep_for(20000ms);


        SPDLOG_INFO("+++ query charge vol in");
        ret = dcm.QueryVoltageInCharge();
        if(false == ret){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE 03 rsp null");
            return CapCheckStates::IDLE;
        }
        //采集母线电压
        float v_bus = dcm.GetChargeVolIn();
        std::this_thread::sleep_for(100ms);

        ret = dcm.QueryVoltageOutCharge();
        if(false == ret || false == ret_5){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE 10 rsp null");
            return CapCheckStates::IDLE;
        }

        float v_charge_out = dcm.GetChargeVolOut();
        CapacityCheck::GetInstance().GetCheckInfo().v_d1 = v_charge_out - v_bus;
        std::this_thread::sleep_for(100ms);

        float current_ai = Tool::MeasureCurrentAi(gno);

        if(false == dcm.QueryChargeCurrentOut()){
            CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
            CapacityCheck::GetInstance().GetCheckInfo().alarm_k1 = "异常";
            CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
            SPDLOG_ERROR("------------------> K1K2 -> IDLE 12 rsp null");
            CapacityCheck::GetInstance().Invalidate(0);
            return CapCheckStates::IDLE;
        }
        float i_dc_out = dcm.GetChargeCurrentOut();
        float i_diff = i_dc_out - current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().i_d1 = 20+current_ai;
        CapacityCheck::GetInstance().Invalidate(0);
        std::this_thread::sleep_for(100ms);

        if(i_diff < 19 || i_diff > 21){
            //通过k1的电流为20A
            SPDLOG_TRACE("+++ set charge out 20+ai to:{0}", 20+current_ai);
            ret = dcm.SetChargeCurrentOut(20 + current_ai);
            if(false == ret){
                CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
                CapacityCheck::GetInstance().GetCheckInfo().alarm_d1 = "异常";
                CapacityCheck::GetInstance().Invalidate(0);
                SPDLOG_ERROR("------------------> K1K2 -> IDLE 15 rsp null");
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(1000ms);
        }else{
            break;
        }
    }

    ret = dcm.QueryVoltageOutCharge();
    if(false == ret || false == ret_5){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE 10 rsp null");
        return CapCheckStates::IDLE;
    }

    float v_charge_out = dcm.GetChargeVolOut();
    if(fabs(v_charge_out - v_bus) > 0.9){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE 16 v_bus:{0} - v_charge_out:{1} > 0.9");
        return CapCheckStates::IDLE;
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

    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    SPDLOG_INFO("------------------------> state switch to CAP_PRE_DISCHARGE");

    return CapCheckStates::CAP_PRE_DISCHARGE;
}


void StateD1::ActionAfterFailure(){
    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
    CapacityCheck::GetInstance().GetCheckInfo().alarm_d1 = "异常";
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
    DcManager::GetInstance().CloseChargeIn();
    DcManager::GetInstance().CloseChargeOut();
    CapacityCheck::GetInstance().Invalidate(0);

    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
}


CapCheckStates StateD1::Abort(){
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = std::time(nullptr);
    CapacityCheck::GetInstance().Invalidate(0);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    return CapCheckStates::IDLE;
}

CapCheckStates StateD1::GetState(){
    return CapCheckStates::IDLE;
}

void StateD1::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
};

void StateD1::Clear(){
}

void StateD1::Reset(){
}

}
}