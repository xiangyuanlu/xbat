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

    thread recvThread(&DCDCManager::RecvLoop, this);
    recvThread.detach();

    thread processThread(&DCDCManager::ProcessRsp, this);
    processThread.detach();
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

            // Util::CanFrameSocket sock_frm;
            // sock_frm.len = req_can_frm->GetData(sock_frm.data);
            // sock_frm.can_id = req_can_frm->GetCanId();
            // Util::CanFrameSocket sock_frm(sock_frm);
            // auto rt_write = socket_can_->Write(sock_frm);

shared_ptr<CanFrame> DCDCManager::GetReq(uint64_t pair_id){
    std::unique_lock<mutex> lk(mtxReqs_);
    if(0!= req_frames_.count(pair_id)){
        return req_frames_[pair_id];
    }else{
        return nullptr;
    }
}

void DCDCManager::RmReq(uint64_t pair_id){
    std::unique_lock<mutex> lk(mtxReqs_);
    req_frames_.erase(pair_id);
}

void DCDCManager::RecvLoop(){
    Util::CanFrameSocket sock_frm;
    memset(&sock_frm, 0, sizeof(Util::CanFrameSocket));
    while (true){
        auto rt_read = socket_can_->Read(sock_frm);
        if(Util::STATUS_OK == rt_read){
            auto rsp_can_frm = std::make_shared<CanFrame>(sock_frm.can_id, sock_frm.data, sock_frm.len);
            rsp_frm_que_.enqueue(rsp_can_frm);
            memset(&sock_frm, 0, sizeof(Util::CanFrameSocket));
        }
    }
}

void DCDCManager::ProcessRsp(){
    std::shared_ptr<CanFrame> frm = nullptr;
        while (true){
        frm = nullptr;
        bool has_frm = rsp_frm_que_.try_dequeue(frm);
        if(has_frm && frm){
            uint64_t pair_id = frm->GetPairFrameId();
                        SPDLOG_INFO("<------02 read can_id:{0} src:{1} dst:{2} frm_id:{3}",
                Util::UtilString::Uint32ToString(frm->GetCanId()),
                Util::UtilString::Uint32ToString(frm->GetSrcAddr()),
                Util::UtilString::Uint32ToString(frm->GetDstAddr()),
                Util::UtilString::Uint64ToString(pair_id));
            auto pair_req = GetReq(pair_id);
            if (nullptr != pair_req){
                SPDLOG_INFO("<+++++ read find pair request");
                pair_req->Ack(frm);
                RmReq(pair_id);
            }
        }
    }
}


void DCDCManager::AddReq(shared_ptr<CanFrame> req){
    std::unique_lock<mutex> lk(mtxReqs_);
    req_frames_[req->GetFrameId()] = req;
}

void DCDCManager::StartDetect(){
    // std::this_thread::sleep_for(10000ms);       //dcdc need 9s to address

    for (int i = 0; i <1; i++){
        for(int add = 0; add <3; add++){
            uint8_t data[4];
            memset(data, 0, 4);
            // Util::CanFrame cf_to_write(0x0F, add, 0x01, 0x0056,data, 4);
            auto req_can_frm = std::make_shared<CanFrame>(0xF0, add, 0x01, 0x0056,data, 4);
            Util::CanFrameSocket sock_frm;
            sock_frm.len = req_can_frm->GetData(sock_frm.data);
            sock_frm.can_id = req_can_frm->GetCanId();
            auto rt_write = socket_can_->Write(sock_frm);
            AddReq(req_can_frm);
            SPDLOG_INFO("------> send ret:{0}", rt_write);
            SPDLOG_INFO("------> send can_id:{0} src:{1} dst:{2} frm_id:{3}",
                Util::UtilString::Uint32ToString(sock_frm.can_id),
                Util::UtilString::Uint32ToString(req_can_frm->GetSrcAddr()),
                Util::UtilString::Uint32ToString(req_can_frm->GetDstAddr()),
                Util::UtilString::Uint64ToString(req_can_frm->GetFrameId()));
            auto rsp = req_can_frm->Wait(TIMEOUT_50);
            if(nullptr != rsp){

            }
            // Util::CanFrame cf_to_read;
            // int k = 0;
            // while (k++ < 10){
            //     auto rt_read = socket_can_->Read(cf_to_read);
            //     uint32_t can_id = cf_to_read.id;

            //     if(1 == rt_read){
            //         uint8_t src_addr = (can_id & SRC_ADD_MASK) >> 3;
            //         uint8_t dst_addr = (can_id & DST_ADD_MASK) >> 11;

            //         SPDLOG_INFO("<------ read can_id:{0} src:{1} dst:{2}",
            //                     Util::UtilString::Uint32ToString(can_id),
            //                     Util::UtilString::Uint32ToString(src_addr),
            //                     Util::UtilString::Uint32ToString(dst_addr));
            //         break;
            //     }
            // }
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
