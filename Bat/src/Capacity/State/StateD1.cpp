#include "Capacity/State/StateD1.h"
#include "Capacity/CapacityCheck.h"
namespace Xbat {
namespace Capacity {


CapCheckStates StateD1::Do(){
    SPDLOG_INFO("--------------------------------start D Check---");
    auto &dcm = DcManager::GetInstance();
    dcm.SwitchRoom(2);
    SPDLOG_TRACE("root switch to 2");
    int gno = CapacityCheck::GetInstance().GetGroupNo();
    CapacityCheck::GetInstance().GetCheckInfo().alarm_d1 = "-";
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::CAP_CHECK;
    // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "断开";
    //???k1默认是开开始关
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);
    SPDLOG_INFO("+++ set DO1_OUT to 1");
    std::this_thread::sleep_for(1000ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);


    bool ret_5 = dcm.QueryTemp();
    if(false == ret_5){
        SPDLOG_ERROR("------------------> D1 -> IDLE  query temp rsp null");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    float temp = dcm.GetMaxTemp();
    CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
    SPDLOG_TRACE("after query temp :{0}", temp);
    std::this_thread::sleep_for(100ms);

    bool ret = dcm.QueryVoltageInCharge();
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE query charge in vol rsp null");
        return CapCheckStates::IDLE;
    }
    //采集母线电压
    float v_bus = dcm.GetChargeVolIn();
    SPDLOG_INFO("after query charge vol in as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    SPDLOG_INFO("+++ set charge out i:{0}", 20);
    ret = dcm.SetChargeCurrentOut(20);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE set charge out i rsp null");
        return CapCheckStates::IDLE;
    }

    if(true == abort_){
        return AbortAction();
    }

    std::this_thread::sleep_for(1000ms);

    SPDLOG_INFO("+++ set charge out vol:{0}", v_bus + 1);
    ret = dcm.SetChargeVolOut(v_bus + 1);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE set charge out vol0 rsp null");
        return CapCheckStates::IDLE;
    }

    if(true == abort_){
        return AbortAction();
    }

    std::this_thread::sleep_for(3000ms);

    if(true == abort_){
        return AbortAction();
    }

    SPDLOG_INFO("+++ open charge in & out");
    if(false == dcm.OpenChargeIn() || false == dcm.OpenChargeOut()){
        SPDLOG_ERROR("------------------> D1 -> IDLE open charge in & out rsp null");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }

    std::this_thread::sleep_for(2000ms);
    if(true == abort_){
        return AbortAction();
    }
    time_t tm_start = time(NULL);
    time_t tm_emd = tm_start;
    //30
    while (tm_emd -tm_start < 30){
        tm_emd = std::time(nullptr);

        SPDLOG_INFO("+++ set charge out i:{0}", 20);
        bool ret = dcm.SetChargeCurrentOut(20);
        if(false == ret){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE set charge out i rsp null");
            return CapCheckStates::IDLE;
        }
        std::this_thread::sleep_for(1000ms);

        if(true == abort_){
            return AbortAction();
        }

        SPDLOG_INFO("+++ set charge out vol:{0}", v_bus + 1);
        ret = dcm.SetChargeVolOut(v_bus + 1);
        if(false == ret){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE set charge out vol rsp null");
            return CapCheckStates::IDLE;
        }
        // std::this_thread::sleep_for(20000ms);
        // do not sleep 20s one_time
        for(int i=0; i<5;i++){
        if(true == abort_){
            return AbortAction();
        }

            bool ret_5 = dcm.QueryTemp();
            if(false == ret_5){
                SPDLOG_ERROR("------------------> D1 -> IDLE  query temp rsp null");
                ActionAfterFailure();
                return CapCheckStates::IDLE;
            }
            float temp = dcm.GetMaxTemp();
            SPDLOG_TRACE("after query temp :{0}", temp);
            std::this_thread::sleep_for(4000ms);
        }

        ret = dcm.QueryVoltageInCharge();
        if(false == ret){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE query charge in vol rsp null");
            return CapCheckStates::IDLE;
        }
        //采集母线电压
        float v_bus = dcm.GetChargeVolIn();
        SPDLOG_TRACE("after query charge in vol as v_bus:{0}", v_bus);
        std::this_thread::sleep_for(100ms);

        ret = dcm.QueryVoltageOutCharge();
        if(false == ret){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> D1 -> IDLE query charge out vol rsp null");
            return CapCheckStates::IDLE;
        }
        float v_charge_out = dcm.GetChargeVolOut();
        SPDLOG_TRACE("after query charge out vol as v_charge_out:{0}", v_charge_out);

        CapacityCheck::GetInstance().GetCheckInfo().v_d1 = v_charge_out - v_bus;
        CapacityCheck::GetInstance().Invalidate(0);
        std::this_thread::sleep_for(100ms);

        if(true == abort_){
            return AbortAction();
        }
        float current_ai = Tool::MeasureCurrentAi(gno);

        CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);

        if(false == dcm.QueryChargeCurrentOut()){
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        float i_dc_out = dcm.GetChargeCurrentOut();
        SPDLOG_TRACE("after query charge out i :{0}", i_dc_out);

        float i_diff = i_dc_out - current_ai;
        CapacityCheck::GetInstance().GetCheckInfo().i_d1 = 20+current_ai;
        CapacityCheck::GetInstance().Invalidate(0);
        std::this_thread::sleep_for(100ms);

        if(i_diff < 19 || i_diff > 21){
            //通过k1的电流为20A
            SPDLOG_TRACE("+++ set charge out 20+ai to:{0}", 20+current_ai);
            ret = dcm.SetChargeCurrentOut(20 + current_ai);
            if(false == ret){
                ActionAfterFailure();
                SPDLOG_ERROR("------------------> K1K2 -> IDLE set charge out i rsp null");
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(1000ms);
        }else{
            break;
        }
    }

    if(true == abort_){
        return AbortAction();
    }

    ret = dcm.QueryVoltageOutCharge();
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE 10 rsp null");
        return CapCheckStates::IDLE;
    }
    float v_charge_out = dcm.GetChargeVolOut();

    ret = dcm.QueryVoltageInCharge();
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> D1 -> IDLE query charge in vol rsp null");
        return CapCheckStates::IDLE;
    }
    //采集母线电压
    v_bus = dcm.GetChargeVolIn();
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;;
    CapacityCheck::GetInstance().Invalidate(0);
    SPDLOG_TRACE("after query charge vol v_out:{0}  v_bus:{1}", v_charge_out, v_bus);
    std::this_thread::sleep_for(100ms);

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
    // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "闭合";

    SPDLOG_INFO("------------------------> state switch to CAP_PRE_DISCHARGE");

    return CapCheckStates::CAP_PRE_DISCHARGE;
}


void StateD1::ActionAfterFailure(){
    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
    CapacityCheck::GetInstance().GetCheckInfo().alarm_d1 = "异常";
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::SELF_CHECK_FAILED);
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().Invalidate(0);
    CapacityCheck::GetInstance().ConsCompleteEvent();

    DcManager::GetInstance().CloseChargeIn();
    std::this_thread::sleep_for(100ms);
    DcManager::GetInstance().CloseChargeOut();

    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "闭合";
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
}


CapCheckStates StateD1::Abort(){
    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::USER_STOP;
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::USER_STOP);
    SPDLOG_ERROR("------------------> K1K2 -> IDLE abort is true");
    CapacityCheck::GetInstance().Invalidate(0);
    abort_ = false;
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
    CapacityCheck::GetInstance().ConsCompleteEvent();
    return CapCheckStates::IDLE;
}

CapCheckStates StateD1::GetState(){
    return CapCheckStates::D1;
}

void StateD1::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
};

void StateD1::Clear(){
}

void StateD1::Reset(){
}

CapCheckStates StateD1::AbortAction(){
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::USER_STOP;
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    SPDLOG_ERROR("------------------> D1 -> IDLE abort is true");
    CapacityCheck::GetInstance().Invalidate(0);
    abort_ = false;
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_CHARGE;

    return CapCheckStates::IDLE;
}

}
}