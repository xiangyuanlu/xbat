#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <spdlog/spdlog.h>
#include "spdlog/fmt/bin_to_hex.h"

#include <Transfer/Can.h>
#include <iomanip>
#include <sstream>
#include <CRC.h>

/* CAN DLC to real data length conversion helpers */

namespace Xbat {
namespace Transfer {
#define SRC_ADD_MASK 0x000007F8
#define DST_ADD_MASK 0x0007F800

    CanFrame::CanFrame(uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t *buf, uint8_t blen){
        src_id = s_id;
        dst_id = d_id;
        value_type = v_type;
        is_req = true;
        req_msg_type = m_type;

        can_id = 0x064 << 20;
        can_id = can_id | 1 << 19;
        can_id = can_id | d_id << 11;
        can_id = can_id | s_id << 3;
        can_id = can_id | 0x01 << 1;
        can_id = can_id | 0x01;

        data[0] = m_type;
        data[1] = 0xF0;
        data[2] = (v_type & 0xFF00) >> 8;
        data[3] = v_type & 0x00FF;
        memcpy(&data[4],buf,blen);
        len = blen + 4;
    }

    CanFrame::CanFrame(uint32_t c_id, uint8_t* buf, uint8_t blen){
        can_id = c_id;
        memcpy(data,buf,blen);
        is_req = false;

        src_id = (can_id & SRC_ADD_MASK) >> 3;
        dst_id = (can_id & DST_ADD_MASK) >> 11;
        value_type = data[2] << 8 | data[3];
        rsp_msg_type = data[0] & 0x7F;
        err =( data[0] & 0x80) >> 7;

    }

    uint8_t CanFrame::GetSrcAddr(){
        return src_id;
    }

    uint8_t CanFrame::GetDstAddr(){
        return dst_id;
    }

    //src dst msg_type value_type
    uint64_t CanFrame::GetFrameId(){
        if(true == is_req){
            uint64_t m_tp = req_msg_type;
            uint64_t d_id = dst_id;
            uint64_t s_id = src_id;

            uint64_t frame_id = value_type;
            frame_id = frame_id | m_tp << 16;
            frame_id = frame_id | d_id << 24;
            frame_id = frame_id | s_id << 32;
            return frame_id;
        }else{
            return 0;
        }
    }

    uint64_t CanFrame::GetPairFrameId(){
        if(false == is_req){
            uint8_t pair_msg_type = rsp_msg_type - 0x40;

            uint64_t m_tp = pair_msg_type;
            uint64_t d_id = dst_id;
            uint64_t s_id = src_id;
            uint64_t frame_id = value_type;
            frame_id = frame_id | pair_msg_type << 16;
            frame_id = frame_id | s_id << 24;
            frame_id = frame_id | d_id << 32;
            return frame_id;
        }else{
            return 0;
        }
    }

    uint32_t CanFrame::GetCanId(){
        return can_id;
    }

    uint8_t CanFrame::GetData(uint8_t* buf){
        memcpy(buf,data,len);
        return len;
    }

    void CanFrame::SetRsp(std::shared_ptr<CanFrame> rp){
        rsp = rp;
    }

    std::shared_ptr<CanFrame> CanFrame::Wait(int to) {
        std::unique_lock<std::mutex> lk(mtx_);
        cond_.wait_for(lk, to * 1ms, [this] { return rsp != nullptr; });

        return rsp;
    }

    void CanFrame::Ack(std::shared_ptr<CanFrame> rp) {
        std::lock_guard<std::mutex> lk(mtx_);
        rsp = rp;
        cond_.notify_all();
    }
}
}