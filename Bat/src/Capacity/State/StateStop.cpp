#include "Capacity/State/StateStop.h"

namespace Xbat {
namespace Capacity {

CapCheckStates StateStop::Do(){
    return CapCheckStates::IDLE;
}

CapCheckStates StateStop::Abort(){
    return CapCheckStates::IDLE;
}

CapCheckStates StateStop::GetState(){
    return CapCheckStates::IDLE;
}
void StateStop::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};
void StateStop::Clear(){
}

void StateStop::Reset(){
}

CapCheckStates StateStop::AbortAction(){
    return CapCheckStates::IDLE;
}

}
}