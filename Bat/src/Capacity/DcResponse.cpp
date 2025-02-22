#include "Capacity/DcResponse.h"
#include <string.h>
#include "SocketCan.h"

namespace Xbat {
namespace Capacity {

DcResponse::DcResponse(uint32_t c_id, uint8_t* buf, uint8_t blen){
    can_id = c_id;
    memcpy(data,buf,blen);

    ptp = (can_id & PTP_MASK) >> 19;
    src_id = (can_id & SRC_ADD_MASK) >> 3;
    dst_id = (can_id & DST_ADD_MASK) >> 11;
    value_type = data[2] << 8 | data[3];
    msg_type = data[0] & 0x7F;
    err =( data[0] & 0x80) >> 7;
}

uint64_t DcResponse::GetPairFrameId(){
    uint8_t pair_msg_type = msg_type - 0x40;

    uint64_t m_tp = pair_msg_type;
    uint64_t d_id = dst_id;
    uint64_t s_id = src_id;
    uint64_t frame_id = value_type;
    frame_id = frame_id | pair_msg_type << 16;
    frame_id = frame_id | s_id << 24;
    frame_id = frame_id | d_id << 32;
    return frame_id;
}

float DcResponse::GetFloat4(){
    float f = FLOAT_MAX;
    uint8_t buf[4] = {0,0,0,0};
    buf[0] = data[7];
    buf[1] = data[6];
    buf[2] = data[5];
    buf[3] = data[4];

    memcpy(&f, buf, 4);
    return f;
}

uint32_t DcResponse::GetUint4(){
    uint32_t ret = 0;
    uint8_t buf[4] = {0,0,0,0};
    buf[0] = data[7];
    buf[1] = data[6];
    buf[2] = data[5];
    buf[3] = data[4];

    memcpy(&ret, buf, 4);
    return ret;
}

}
}