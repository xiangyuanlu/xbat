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

    //???k1默认是开开始关
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 1);    //k1 闭合
    SPDLOG_INFO("+++ set DO1_OUT to 1");
    std::this_thread::sleep_for(3000ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 1);    //k1 闭合
    SPDLOG_INFO("+++ set DO2_OUT to 1");
    std::this_thread::sleep_for(1000ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);

    //close
    // SPDLOG_INFO("+++ discharge in & out");
    // bool ret_2 = dcm.CloseDischargeIn();
    // bool ret_4 = dcm.CloseDischargeOut();
    bool ret_5 = dcm.QueryTemp();
    if(false == ret_5){
    // if(false == ret_5){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query temp rsp null");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    float temp = dcm.GetMaxTemp();
    CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
    CapacityCheck::GetInstance().Invalidate(0);
    SPDLOG_TRACE("after query dc temp max:{0}", temp);

    //放电模块默认开关机及默认电压限制设置已在探测阶段完成.此处不需要再设置

    //20A恒流输出
    SPDLOG_INFO("+++ set discharge out i:{0}", 30);
    bool ret = dcm.SetDischargeCurrentOut(30);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set discharge out i rsp null");
        return CapCheckStates::IDLE;
    }

    if(true == abort_){
        return AbortAction();
    }

    std::this_thread::sleep_for(1000ms);

    if(true == abort_){
        return AbortAction();
    }
    ret = dcm.QueryVoltageOutDischarge();
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query dis vol out rsp null");
        return CapCheckStates::IDLE;
    }
    //采集母线电压
    float v_bus = dcm.GetDischargeVolOut();
    SPDLOG_INFO("+++ after query discharge vol out as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    SPDLOG_INFO("+++ set discharge out vol:{0}", v_bus + 1);
    ret = dcm.SetDischargeVolOut(v_bus + 1);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis vol out rsp null");
        return CapCheckStates::IDLE;
    }

    if(true == abort_){
        return AbortAction();
    }
    std::this_thread::sleep_for(1000ms);
    if(true == abort_){
        return AbortAction();
    }
    // //???采集电池组电流
    // float current_ai = Tool::MeasureCurrentAi(gno);
    // CapacityCheck::GetInstance().GetCheckInfo().i_k1 = dcm.GetChargeVolIn();
    // CapacityCheck::GetInstance().GetCheckInfo().i_group = current_ai;

    SPDLOG_INFO("+++ open discharge in & out");
    if(false == dcm.OpenDischargeIn() || false == dcm.OpenDischargeOut()){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE open dis in&out rsp null");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }

    if(true == abort_){
        return AbortAction();
    }
    std::this_thread::sleep_for(2000ms);
    if(true == abort_){
        return AbortAction();
    }

    float i_out_dest = 25;
    SPDLOG_INFO("+++ set discharge out i:{0}", i_out_dest);
    ret = dcm.SetDischargeCurrentOut(i_out_dest);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out i rsp null");
        return CapCheckStates::IDLE;
    }

    if(true == abort_){
        return AbortAction();
    }
    std::this_thread::sleep_for(1000ms);
    if(true == abort_){
        return AbortAction();
    }

    SPDLOG_INFO("+++ set discharge out vol:{0}", v_bus + 1);
    ret = dcm.SetDischargeVolOut(v_bus + 1);
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out vol rsp null");
        return CapCheckStates::IDLE;
    }

//    std::this_thread::sleep_for(20000ms);
    for (int i = 0; i < 5; i++){
        bool ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query temp rsp null");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        float temp = dcm.GetMaxTemp();
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);
        SPDLOG_TRACE("after query dc temp max:{0}", temp);
        std::this_thread::sleep_for(4000ms);
        if(true == abort_){
            return AbortAction();
        }
    }

    ret = dcm.QueryVoltageOutDischarge();
    if(false == ret){
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query dis out vol rsp null");
        ActionAfterFailure();
        return CapCheckStates::IDLE;
    }
    //采集母线电压
    v_bus = dcm.GetDischargeVolOut();
    SPDLOG_INFO("query discharge vol out as v_bus:{0}", v_bus);
    CapacityCheck::GetInstance().GetCheckInfo().v_bus = v_bus;
    CapacityCheck::GetInstance().Invalidate(0);
    std::this_thread::sleep_for(100ms);

    ret = dcm.QueryVoltageInDischarge();
    if(false == ret){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query dis in vol rsp null");
        return CapCheckStates::IDLE;
    }
    //采集母线电压
    float v_dc_in = dcm.GetDischargeVolIn();
    SPDLOG_INFO("query discharge vol in v_bat:{0}", v_dc_in);
    std::this_thread::sleep_for(1000ms);
    if(true == abort_){
        return AbortAction();
    }

    time_t tm_start = time(NULL);
    time_t tm_emd = tm_start;
    float current_ai = 0;
    //30
    while (tm_emd - tm_start < 60){
        tm_emd = std::time(nullptr);
        current_ai = Tool::MeasureCurrentAi(gno);   //负
        SPDLOG_INFO("query current_ai:{0}", current_ai);

        if(current_ai > -29){
            i_out_dest = i_out_dest + 1;
            SPDLOG_INFO("+++ set discharge out i:{0}", i_out_dest);
            ret = dcm.SetDischargeCurrentOut(i_out_dest);
            if(false == ret){
                ActionAfterFailure();
                SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out i rsp null");
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(2000ms);         
        }else if(current_ai < -31){
            i_out_dest = i_out_dest - 1;
            SPDLOG_INFO("+++ set discharge out i:{0}", i_out_dest);
            ret = dcm.SetDischargeCurrentOut(i_out_dest);
            if(false == ret){
                ActionAfterFailure();
                SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE set dis out i rsp null");
                return CapCheckStates::IDLE;
            }
            std::this_thread::sleep_for(2000ms);         
        }

        if(true == abort_){
            return AbortAction();
        }

        ret_5 = dcm.QueryTemp();
        if(false == ret_5){
            ActionAfterFailure();
            SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE query temp rsp null");
            return CapCheckStates::IDLE;
        }

        temp = dcm.GetMaxTemp();
        SPDLOG_INFO("after query temp:{0}", temp);
        CapacityCheck::GetInstance().GetCheckInfo().temp_inner = temp;
        CapacityCheck::GetInstance().Invalidate(0);
        if(temp > 85){
            SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE 12 rsp null");
            ActionAfterFailure();
            return CapCheckStates::IDLE;
        }
        std::this_thread::sleep_for(1000ms);
    }

    if(true == abort_){
        return AbortAction();
    }
    if( fabs(current_ai) < 29 || fabs(current_ai) > 31 ){
        ActionAfterFailure();
        SPDLOG_ERROR("------------------> FRONT_DISCHARGE -> IDLE current_ai illegal value:{0} range[29,31]",current_ai);
        return CapCheckStates::IDLE;
    }
    SPDLOG_INFO("------------> state switch to CAP_DISCHARGE");

    return CapCheckStates::CAP_DISCHARGE;
}

void StateFrontDischarge::ActionAfterFailure(){
    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::SELF_CHECK_FAILED;
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().Invalidate(0);
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::SELF_CHECK_FAILED);
    CapacityCheck::GetInstance().ConsCompleteEvent();

    auto &dcm = DcManager::GetInstance();
    dcm.CloseDischargeIn();
    std::this_thread::sleep_for(100ms);
    dcm.CloseDischargeOut();
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(1000ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    // CapacityCheck::GetInstance().GetCheckInfo().k1_status = "闭合";
    CapacityCheck::GetInstance().GetCheckInfo().charge_status = ChargeStatus::GROUP_FULLCHARGE;
}

CapCheckStates StateFrontDischarge::Abort(){
    abort_ = true;
    return CapCheckStates::IDLE;
}

CapCheckStates StateFrontDischarge::GetState(){
    return CapCheckStates::CAP_PRE_DISCHARGE;
}

void StateFrontDischarge::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateFrontDischarge::Clear(){
}

void StateFrontDischarge::Reset(){
}

CapCheckStates StateFrontDischarge::AbortAction(){
    CapacityCheck::GetInstance().GetCheckInfo().check_failed = CapCheckFailed::USER_STOP;
    CapacityCheck::GetInstance().GetCheckInfo().time_stop = time(NULL);
    CapacityCheck::GetInstance().UpdateCapCheckBatInfo();
    CapacityCheck::GetInstance().Invalidate(0);
    RecordManager::GetInstance().RecordComplete(time(NULL), CapCheckFailed::USER_STOP);
    CapacityCheck::GetInstance().ConsCompleteEvent();

    abort_ = false;
    auto &dcm = DcManager::GetInstance();
    dcm.CloseDischargeIn();
    std::this_thread::sleep_for(100ms);
    dcm.CloseDischargeOut();
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 1);
    std::this_thread::sleep_for(100ms);
    Config::ConfigGpio::GetInstance().OUT("DO2_OUT", 0);
    SPDLOG_INFO("+++ set DO2_OUT to 0");
    std::this_thread::sleep_for(1000ms);
    Config::ConfigGpio::GetInstance().OUT("DO1_OUT", 0);
    SPDLOG_INFO("+++ set DO1_OUT to 0");
    std::this_thread::sleep_for(5ms);
    Config::ConfigGpio::GetInstance().OUT("DO_LE", 0);
    return CapCheckStates::IDLE;
}

}
}