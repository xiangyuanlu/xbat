#include "Capacity/CanBus.h"
#include <spdlog/spdlog.h>
using namespace std;

namespace Xbat {
namespace Capacity {

CanBus::CanBus(std::string &nm){
    can_name = nm;
}
CanBus::~CanBus(){
    running = false;
    for(auto &item: threads_){
        if(item.joinable()){
            item.join();
        }
    }
    threads_.clear();
    SPDLOG_INFO("canbus exit success");

}

Util::SocketCanStatus CanBus::Open(){
    socket_can_ = std::make_shared<Util::SocketCan>();
    auto can_open  = socket_can_->Open(can_name);
    if(Util::STATUS_OK != can_open){
        SPDLOG_ERROR("can0 open failed, return value:{0}", can_open);
        return can_open;
    }else{
        SPDLOG_ERROR("can0 open success");
        thread sendThread(&CanBus::SendLoop, this);
        thread recvThread(&CanBus::RecvLoop, this);
        thread processThread(&CanBus::ProcessRsp, this);
        threads_.push_back(std::move(sendThread));
        threads_.push_back(std::move(recvThread));
        threads_.push_back(std::move(processThread));
        return can_open;
    }
}

std::shared_ptr<DcRequest> CanBus::QuerySync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen){
    std::shared_ptr<DcRequest> req = std::make_shared<DcRequest>(dc_type ,s_id, d_id, m_type, v_type,buf, blen);
    {
        std::unique_lock<mutex> lk(mtx_reqs_);
        req_frms_[req->GetFrameId()] = req;
        // SPDLOG_ERROR("req frms save id:{0}", req->GetFrameId());
    }
    {
        std::unique_lock<std::mutex> lk(mutex_hig_);
        prio_hig_.push(std::weak_ptr<DcRequest>(req));
    }
    return req;
}


void CanBus::RetrySync(std::shared_ptr<DcRequest> req){
    {
        std::unique_lock<std::mutex> lk(mutex_hig_);
        prio_hig_.push(std::weak_ptr<DcRequest>(req));
    }
}


std::shared_ptr<DcRequest> CanBus::QueryAsync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen){
    std::shared_ptr<DcRequest> req = std::make_shared<DcRequest>(dc_type ,s_id, d_id, m_type, v_type,buf, blen);
    {
        std::unique_lock<mutex> lk(mtx_reqs_);
        req_frms_[req->GetFrameId()] = req;
    }
    {
        std::lock_guard<std::mutex> lk(mutex_low_);
        prio_low_.push(std::weak_ptr<DcRequest>(req));
    }

    return req;
}


void CanBus::SendLoop() {
    while (running) {
        std::shared_ptr<DcRequest> req = nullptr;
        {
            std::lock_guard<std::mutex> lk(mutex_hig_);
            if (!prio_hig_.empty()) {
                auto req_w = prio_hig_.front();
                if(! req_w.expired() ) {
                    req = prio_hig_.front().lock();
                }
                prio_hig_.pop();
            }
        }

      if (req == nullptr) {
            std::lock_guard<std::mutex> lk(mutex_low_);
            if (!prio_low_.empty()) {
                auto req_w = prio_low_.front();
                if(! req_w.expired() ) {
                    req = prio_low_.front().lock();
                }
                prio_low_.pop();
            }
      }

      if(nullptr != req){
        Util::CanFrameSocket sock_frm;
        sock_frm.len = req->GetData(sock_frm.data);
        sock_frm.can_id = req->GetCanId();
        auto rt_write = socket_can_->Write(sock_frm);
        if(Util::SocketCanStatus::STATUS_OK != rt_write){
            SPDLOG_ERROR("socket_can write failed ret:{0}",rt_write);
        }
        // SPDLOG_INFO("------> send can_id:{0} src:{1} dst:{2} frm_id:{3}",
        //     Util::UtilString::Uint32ToString(sock_frm.can_id),
        //     Util::UtilString::Uint32ToString(req->GetSrcAddr()),
        //     Util::UtilString::Uint32ToString(req->GetDstAddr()),
        //     Util::UtilString::Uint64ToString(req->GetFrameId()));
      }
    std::this_thread::sleep_for(50ms);
  }
}

void CanBus::RecvLoop(){
    Util::CanFrameSocket sock_frm;
    memset(&sock_frm, 0, sizeof(Util::CanFrameSocket));
    while (running){
        if(nullptr != socket_can_){
            auto rt_read = socket_can_->Read(sock_frm);
            if(Util::SocketCanStatus::STATUS_OK == rt_read){
                auto can_frm = std::make_shared<DcResponse>(sock_frm.can_id, sock_frm.data, sock_frm.len);
                rsp_frms_.enqueue(can_frm);
                memset(&sock_frm, 0, sizeof(Util::CanFrameSocket));
            }else{
                std::this_thread::sleep_for(50ms);
            }
        }else{
            std::this_thread::sleep_for(50ms);
        }
    }
}

// if(false == frm->IsPtp()){
//     SPDLOG_INFO("<<<<<:{0}",frm->DumpId());
//     //broadcast is pkg between dcdcs, throw them
// }
void CanBus::ProcessRsp(){
    std::shared_ptr<DcResponse> frm = nullptr;
    while (running){
        frm = nullptr;
        bool has_frm = rsp_frms_.try_dequeue(frm);
        if(has_frm && frm && frm->IsPtp()){
            uint64_t pair_id = frm->GetPairFrameId();
            auto pair_req = FindReq(pair_id);
            if (nullptr != pair_req){
                pair_req->Ack(frm);
                RmReq(pair_id);
            }
        }
    }
}

shared_ptr<DcRequest> CanBus::FindReq(uint64_t pair_id){
    std::unique_lock<mutex> lk(mtx_reqs_);
    if(0!= req_frms_.count(pair_id)){
        return req_frms_[pair_id];
    }else{
        return nullptr;
    }
}

void CanBus::RmReq(uint64_t pair_id){
    std::unique_lock<mutex> lk(mtx_reqs_);
    req_frms_.erase(pair_id);
}

}
}


