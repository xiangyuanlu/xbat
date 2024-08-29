#pragma once

#include "StateBiz.h"


namespace Xbat {
namespace Capacity {

class StateIdle : public StateBiz{
public:
    CapCheckStates Do() override;
    CapCheckStates Abort() override;
    CapCheckStates GetState() override;
    void SetCapCheck(std::shared_ptr<CapacityCheck> cc) override;

    void Clear() override;
    void Reset() override;
    CapCheckStates AbortAction() override;
    CapCheckStates ActionAfterFailure();
    void SetGroupNo(int gno) override;

private:
    std::weak_ptr<CapacityCheck> capcheck_;
    CapCheckStates state_; // enum
    bool abort_ = false;
    int group_no_;
};

}
}