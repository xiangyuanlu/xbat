#include "Capacity/State/StateIdle.h"


namespace Xbat {
namespace Capacity {


CapCheckStates StateIdle::Do(){
    SPDLOG_INFO("come in state idle");
    std::this_thread::sleep_for(1000ms);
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

}
}