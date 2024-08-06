#include "Capacity/State/StateIdle.h"


namespace Xbat {
namespace Capacity {


CapCheckStates StateIdle::Do(){
    std::this_thread::sleep_for(1000ms);
    SPDLOG_INFO("------ in idle ---");
    return CapCheckStates::IDLE;
}

CapCheckStates StateIdle::Abort(){
    return CapCheckStates::IDLE;
}

CapCheckStates StateIdle::GetState(){
    return CapCheckStates::IDLE;
}

void StateIdle::SetCapCheck(std::shared_ptr<CapacityCheck> cc){
    capcheck_ = cc;
};

void StateIdle::Clear(){
}

void StateIdle::Reset(){
}

CapCheckStates StateIdle::AbortAction(){
    return CapCheckStates::IDLE;
}

}
}