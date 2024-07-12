#pragma once

#include "StateChargeWait.h"

namespace Xbat {
namespace Capacity {

class StateDischarge : public StateBiz{
public:
    // StateDischarge(float r_i):range_i(r_i){};
    CapCheckStates Do() override;
    // {}
    CapCheckStates Abort() override;
    CapCheckStates GetState() override;
    void SetCapCheck(std::shared_ptr<CapacityCheck> cc) override;
    CapCheckStates AbortAction() override;

    void Clear() override;
    void Reset() override;
    void ActionAfterFailure();
    bool ThresCheck();

private:
    std::weak_ptr<CapacityCheck> capcheck_;
    CapCheckStates state_;      //对外的接口是BizState,要获取实际的具体状态,还需要GetStat()
    CapCheckFailed failed_;
    float range_i;
    bool abort_ = false;
};

}
}