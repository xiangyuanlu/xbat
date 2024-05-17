#include <Transfer/DCDCManager.h>
#include <spdlog/spdlog.h>
#include <thread>
#include "spdlog/fmt/bin_to_hex.h"
#include "UtilString.h"
namespace Xbat {
namespace Transfer {

DCDCManager::DCDCManager() {
    socket_can_ = make_shared<Util::SocketCan>();
    auto can_open  = socket_can_->Open("can0");
    if(Util::STATUS_OK != can_open){
        SPDLOG_ERROR("socket can open failed, return value:{0}", can_open);
        return;
    }
    // thread detThread(&DCDCManager::StartDetect, this);
    // detThread.detach();
    // thread recvThread(&DCDCManager::RecvLoop, this);
    // recvThread.detach();
}

DCDCManager::~DCDCManager() {
    if(nullptr != socket_can_){
        socket_can_->Close();
    }
}

DCDCManager &DCDCManager::GetInstance() {
    static DCDCManager mng;
    return mng;
}

void DCDCManager::RecvLoop(){
    Util::CanFrame cf_to_read;
    while (true){
        memset(&cf_to_read, 0, sizeof(Util::CanFrame));
        auto rt_read = socket_can_->Read(cf_to_read);
        if(Util::STATUS_OK == rt_read){
            // rh.fill(0);
            // std::memcpy(rh.data(), &cf_to_write, cf_to_write.len + 6);
            // SPDLOG_TRACE("------ read frame:{0:n}",
            // spdlog::to_hex(std::begin(rh), std::begin(rh) + cf_to_write.len + 6));
            break;
        }
    }
}


    static string Uint32ToString(uint32_t src);
    static string Uint8ToString(uint8_t src);

void DCDCManager::StartDetect(){
    // std::this_thread::sleep_for(10000ms);       //dcdc need 9s to address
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

            // std::array<char, 256> rh;
            // rh.fill(0);
            // std::memcpy(rh.data(), &cf_to_write, 14);
            // SPDLOG_TRACE("------ send frame:{0:n}",
            //         spdlog::to_hex(std::begin(rh), std::begin(rh) + 14));
// #define SRC_ADD_MASK 0x000007F8
// #define DST_ADD_MASK 0x0007F800
            SPDLOG_INFO("------> send ret:{0}", rt_write);
            Util::CanFrame cf_to_read;
            int k = 0;
            while (k++ < 10){
                auto rt_read = socket_can_->Read(cf_to_read);
                uint32_t can_id = cf_to_read.id;

                if(1 == rt_read){
                    uint8_t src_addr = (can_id & 0x000007F8) >> 3;
                    uint8_t dst_addr = (can_id & 0x0007F800) >> 11;

                    SPDLOG_INFO("<------ read can_id:{0} src:{1} dst:{2}",
                                Util::UtilString::Uint32ToString(can_id),
                                Util::UtilString::Uint32ToString(src_addr),
                                Util::UtilString::Uint32ToString(dst_addr));

                    break;
                }
            }
            std::this_thread::sleep_for(100ms);       //dcdc need 9s to address
        }
    }
}


int DCDCManager::CanDetect() {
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
