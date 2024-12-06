#pragma once

#include "StateFrontDischarge.h"

namespace Xbat {
namespace Capacity {

class StateD1 : public StateBiz{
public:
    // StateD1(float r_i):range_i(r_i){};
    CapCheckStates Do() override;
    CapCheckStates Abort(uint8_t type = 0) override;
    CapCheckStates GetState() override;
    void SetCapCheck(std::shared_ptr<CapacityCheck> cc) override;

    void Clear() override;
    void Reset() override;
    CapCheckStates ActionAfterFailure();
    CapCheckStates AbortAction() override;
    void ExitAction();
    void SetGroupNo(int gno) override;

private:
    CapCheckStates state_;      //对外的接口是BizState,要获取实际的具体状态,还需要GetStat()
    CapCheckFailed failed_;
    float range_i;
    uint8_t abort_ = 0;
};

}
}