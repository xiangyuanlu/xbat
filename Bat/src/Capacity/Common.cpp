#include "Capacity/Common.h"
#include <GroupManager.h>
#include <thread>
#include <spdlog/spdlog.h>

namespace Xbat {
namespace Capacity {

float Tool::MeasureCurrentAi(int gno){
    float f = FLOAT_MAX;
    float in_total = 0;

    char buffer[16];
    int times = 0;

    for (int i = 0; i < 5; i++){
        memset(buffer, 0, 16);
        FILE *pipe = popen("cat /sys/bus/iio/devices/iio:device0/in_voltage0_raw", "r");
        if(nullptr != pipe){
            if(NULL != fgets(buffer, 16, pipe)){
                in_total += std::atof(buffer);
                times +=1;
            }
            pclose(pipe);
        }
        std::this_thread::sleep_for(50ms);       //dcdc need 9s to address
    }

    in_total = in_total / times;
    //采样值
    float v_in = (in_total * 1.8 /4096) / 0.178;
    if(v_in < 0.5){
        v_in = 0.5;
    }
    if(v_in > 4.5){
        v_in = 4.5;
    }
    GroupManager& grp_mgr = GroupManager::GetInstance();
    auto group = GroupManager::GetInstance().GetGroup(gno);
    if(nullptr == group){
        return f;
    }
    float range = group->GetGroupInfo().cur_range;
    auto[k,b] = group->GetAiCaliParam();
    // SPDLOG_INFO("--------------- get k:{0} b:{1}",k, b);

    // float range = 200;
    //模拟为3   采样 1024 电压 2.53
    f = (v_in - 2.5) *(range / 2);
    f = f * k + b;
    return f;
}

}
}