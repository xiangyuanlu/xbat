#include "Capacity/DcRequest.h"
#include <string.h>

#include <CRC.h>

namespace Xbat {
namespace Capacity {

DcRequest::DcRequest(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen){
    dcdc_type = dc_type;
    src_id = s_id;
    dst_id = d_id;
    value_type = v_type;
    msg_type = m_type;

    uint32_t v_tmp = dcdc_type;
    can_id = v_tmp << 20;
    v_tmp = 1;
    can_id = can_id | v_tmp << 19;
    v_tmp = d_id;
    can_id = can_id | v_tmp << 11;
    v_tmp = src_id;
    can_id = can_id | v_tmp << 3;
    v_tmp = 0x01;
    can_id = can_id | v_tmp << 1;
    can_id = can_id | 0x01;

    data[0] = m_type;
    data[1] = 0xF0;
    data[2] = (v_type & 0xFF00) >> 8;
    data[3] = v_type & 0x00FF;
    memcpy(&data[4],buf,blen);
    len = blen + 4;
}

uint64_t DcRequest::GetFrameId(){
    uint64_t m_tp = msg_type;
    uint64_t d_id = dst_id;
    uint64_t s_id = src_id;

    uint64_t frame_id = value_type;
    frame_id = frame_id | m_tp << 16;
    frame_id = frame_id | d_id << 24;
    frame_id = frame_id | s_id << 32;
    return frame_id;
}

uint32_t DcRequest::GetCanId(){
    return can_id;
}

uint8_t DcRequest::GetData(uint8_t* buf){
    memcpy(buf,data,len);
    return len;
}

std::shared_ptr<DcResponse> DcRequest::Wait(int to) {
    std::unique_lock<std::mutex> lk(mtx_cond_);
    cond_.wait_for(lk, to * 1ms, [this] { return rsp_ != nullptr; });

    return rsp_;
}

void DcRequest::Ack(std::shared_ptr<DcResponse> rp) {
    std::lock_guard<std::mutex> lk(mtx_cond_);
    rsp_ = rp;
    cond_.notify_all();
}

}
}