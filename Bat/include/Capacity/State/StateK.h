#pragma once

#include "StateD1.h"

namespace Xbat {
namespace Capacity {

class StateK:public StateBiz{
public:
    // StateK(float r_i):range_i(r_i){};
    CapCheckStates Do() override;
    // {
        //判断单体电压,单体温度,单体变化率是否满足要求,
        //满足,return StateD1, StateD1要是CapicityCheck中保存的那个
        //不满足, return StateIdle
    // }
    CapCheckStates Abort(uint8_t type = 0) override;
    CapCheckStates GetState() override;
    void SetCapCheck(std::shared_ptr<CapacityCheck> cc) override;

    //state k1 k2 alarm k1 k2
    std::tuple<uint8_t, uint8_t, uint8_t, uint8_t>  GetKState();
    void Clear() override;
    void Reset() override;
    CapCheckStates AbortAction() override;
    CapCheckStates PreCheck();
    CapCheckStates ActionAfterFailure();
    void ExitAction();
    void SetGroupNo(int gno) override;

private:
    CapCheckStates state_;      //对外的接口是BizState,要获取实际的具体状态,还需要GetStat()
    CapCheckFailed failed_;
    uint8_t state_k1_ = 0;          //0断开 1闭合
    uint8_t state_k2_ = 0;
    uint8_t alarm_k1_ = 0;          //0 正常, 1告警
    uint8_t alarm_k2_ = 0;
    float range_i;
    std::weak_ptr<CapacityCheck> capcheck_;
    uint8_t abort_ = 0;
    bool already_failed_ = false;
};

}
}