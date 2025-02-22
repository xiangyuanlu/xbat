#pragma once
#include "Capacity/Common.h"

namespace Xbat {
namespace Capacity {

class DcResponse{
    public:
        DcResponse(uint32_t c_id, uint8_t* buf, uint8_t blen);
        DcResponse(const DcResponse &) = delete;
        DcResponse & operator=(const DcResponse &) = delete;
            // src dst msg_type val_type
        uint64_t GetPairFrameId();
        uint32_t GetCanId();
        uint8_t GetSrcAddr();
        uint8_t GetDstAddr();
        std::string Dump();
        std::string DumpId();
        float GetFloat4();
        uint32_t GetUint4();
        bool IsPtp(){return ptp;};

    private:
        uint32_t can_id = 0;
        uint8_t dst_id = 0;
        uint8_t src_id = 0;
        uint8_t len = 0;
        uint8_t flags = 0;
        uint8_t data[FRAM_DATA_SIZE];
        uint16_t value_type = 0;
        uint8_t msg_type = 0;
        bool ptp = true;
        bool err = false;
    };
}
}