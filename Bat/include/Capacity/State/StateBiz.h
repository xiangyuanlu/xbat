#pragma once

#include "Capacity/Common.h"
#include <memory>

#include <GroupManager.h>
#include "ConfigGpio.h"
#include <thread>
#include <spdlog/spdlog.h>
#include "Capacity/DcManager.h"
#include "AlarmManager.h"
#include "Capacity/RecordManager.h"

// #include "Capacity/CapacityCheck.h"

// #include "CapacityCheck.h"

namespace Xbat {
namespace Capacity {
class CapacityCheck;

class StateBiz{
public:
//success failed abort();
//do dcMgr
    virtual ~StateBiz();
    virtual CapCheckStates Do() = 0;
    virtual CapCheckStates Abort(uint8_t type = 0) = 0;
    virtual CapCheckStates GetState() = 0;
    virtual void SetCapCheck(std::shared_ptr<CapacityCheck> cc) = 0;
    //清理状态,告警,数据(D1电流 K1内阻)
    virtual void Clear() = 0;
    //回滚DI DO
    virtual void Reset() = 0;
    virtual CapCheckStates AbortAction() = 0;
    virtual void SetGroupNo(int gno) = 0;
    virtual float MeasureCurrentAi_old(int gno);
    virtual void DebugStep();
};

}
}


// float DCDCManager::MeasureCurrentAi(int gno){
//     float f = FLOAT_MAX;
//     float in_total = 0;

//     char buffer[16];
//     int times = 0;

//     for (int i = 0; i < 5; i++){
//         memset(buffer, 0, 16);
//         FILE *pipe = popen("cat /sys/bus/iio/devices/iio:device0/in_voltage0_raw", "r");
//         if(nullptr != pipe){
//             if(NULL != fgets(buffer, 16, pipe)){
//                 in_total += std::atof(buffer);
//                 times +=1;
//             }
//             pclose(pipe);
//         }
//         std::this_thread::sleep_for(50ms);       //dcdc need 9s to address
//     }

//     in_total = in_total / times;
//     //采样值
//     float v_in = (in_total * 1.8 /4096) / 0.178;
//     if(v_in < 0.5){
//         v_in = 0.5;
//     }
//     if(v_in > 4.5){
//         v_in = 4.5;
//     }
//     GroupManager& grp_mgr = GroupManager::GetInstance();
//     auto group = GroupManager::GetInstance().GetGroup(gno);
//     if(nullptr == group){
//         return f;
//     }
//     float range = group->GetGroupInfo().cur_range;
//     // float range = 200;
//     f = (v_in - 2.5) *(range / 2);
//     SPDLOG_INFO("+++ MeasureCurrentAi current_ai:{0}", f);
//     current_ai = f;
//     return f;
// }