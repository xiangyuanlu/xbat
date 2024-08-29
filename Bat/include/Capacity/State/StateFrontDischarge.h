#pragma once

#include "StateDischarge.h"

namespace Xbat {
namespace Capacity {

class StateFrontDischarge : public StateBiz{
public:
    // StateFrontDischarge(float r_i):range_i(r_i){};
    CapCheckStates Do() override;
    CapCheckStates Abort() override;
    CapCheckStates GetState() override;
    void SetCapCheck(std::shared_ptr<CapacityCheck> cc) override;

    void Clear() override;
    void Reset() override;
    CapCheckStates ActionAfterFailure();
    CapCheckStates AbortAction() override;
    void ExitAction();
    void SetGroupNo(int gno) override;

private:
    std::weak_ptr<CapacityCheck> capcheck_;
    CapCheckStates state_;      //对外的接口是BizState,要获取实际的具体状态,还需要GetStat()
    CapCheckFailed failed_;
    float range_i;
    bool abort_ = false;
};

}
}