#pragma once

#include "StateIdle.h"

namespace Xbat {
namespace Capacity {

class StateStop : public StateBiz{
public:
    CapCheckStates Do() override;
    CapCheckStates Abort() override;
    CapCheckStates GetState() override;
    void SetCapCheck(std::shared_ptr<CapacityCheck> cc) override;

    void Clear() override;
    void Reset() override;
    CapCheckStates AbortAction() override;

private:
    std::weak_ptr<CapacityCheck> capcheck_;
    CapCheckStates state_;
    bool abort_ = false;
};

}
}