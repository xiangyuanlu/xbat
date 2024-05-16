#include <Transfer/DCDCManager.h>
#include <spdlog/spdlog.h>
#include <thread>
#include "spdlog/fmt/bin_to_hex.h"

namespace Xbat {
namespace Transfer {

DCDCManager::DCDCManager() {
}

DCDCManager::~DCDCManager() {}

DCDCManager &DCDCManager::GetInstance() {
    static DCDCManager mng;
    return mng;
}

void DCDCManager::StartDetect(){
    std::this_thread::sleep_for(10000ms);       //dcdc need 9s to address
    Util::CanFrame cf_to_write;

    for (int i = 0; i <1; i++){
        for(int add = 0; add <3; add++){
            cf_to_write.id = add;
            cf_to_write.len = 8;
            cf_to_write.data[0] = 0x01;
            cf_to_write.data[1] = 0xF0;
            cf_to_write.data[2] = 0x00;
            cf_to_write.data[3] = 0x56;
            cf_to_write.data[4] = 0x00;
            cf_to_write.data[5] = 0x00;
            cf_to_write.data[6] = 0x00;
            cf_to_write.data[7] = 0x00;
            auto rt_write = socket_can_->Write(cf_to_write);

            std::array<char, 256> rh;
            rh.fill(0);
            // std::memcpy(rh.data(), &cf_to_write, 14);
            // SPDLOG_TRACE("------ send frame:{0:n}",
            //         spdlog::to_hex(std::begin(rh), std::begin(rh) + 14));

            SPDLOG_INFO("------ send ret:{0}", rt_write);
            Util::CanFrame cf_to_read;
            int k = 0;
            while (k++ < 10){
                auto rt_read = socket_can_->Read(cf_to_read);
                SPDLOG_INFO("------ read ret:{0}", rt_read);
                if(1 == rt_read){
                    // rh.fill(0);
                    // std::memcpy(rh.data(), &cf_to_write, cf_to_write.len + 6);
                    // SPDLOG_TRACE("------ read frame:{0:n}",
                    // spdlog::to_hex(std::begin(rh), std::begin(rh) + cf_to_write.len + 6));
                    break;
                }
            }
            std::this_thread::sleep_for(100ms);       //dcdc need 9s to address
        }
    }
}


int DCDCManager::CanDetect() {
    socket_can_ = make_shared<Util::SocketCan>();
    SPDLOG_INFO("------ start detect");
    auto can_open  = socket_can_->Open("can0");
    if(Util::STATUS_OK == can_open){
            SPDLOG_INFO("can0 open success");
    }else{
        SPDLOG_ERROR("can0 open failed, return error code:{0}", can_open);
        return (int)can_open;
    }

    thread detThread(&DCDCManager::StartDetect, this);
    detThread.detach();
}

}
}
