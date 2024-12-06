#include "Capacity/State/StateChargeWait.h"

namespace Xbat {
namespace Capacity {


CapCheckStates StateChargeWait::Do(){
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeWait::Abort(uint8_t type){
    return CapCheckStates::IDLE;
}

CapCheckStates StateChargeWait::GetState(){
    return CapCheckStates::CHARGE_WAIT;
}

void StateChargeWait::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateChargeWait::Clear(){
}

void StateChargeWait::Reset(){
}

CapCheckStates StateChargeWait::AbortAction(){
    return CapCheckStates::IDLE;
}

void StateChargeWait::SetGroupNo(int gno){
;
}

}
}