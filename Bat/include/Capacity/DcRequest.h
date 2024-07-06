#pragma once

#include "Capacity/DcResponse.h"
#include <condition_variable>
#include <memory>

namespace Xbat {
namespace Capacity {

class DcRequest{
public:
    DcRequest(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen);
    DcRequest(const DcRequest &) = delete;
    DcRequest & operator=(const DcRequest &) = delete;
    // src dst msg_type val_type
    uint64_t GetFrameId();
    uint8_t GetSrcAddr();
    uint8_t GetDstAddr();
    uint8_t GetDstLen();
    uint32_t GetCanId();
    uint8_t GetData(uint8_t* buf);

    void Ack(std::shared_ptr<DcResponse> rp);

    std::shared_ptr<DcResponse> Wait(int to);
    std::string Dump();
    std::string DumpId();

private:
    uint8_t dst_id = 0;
    uint8_t src_id = 0;
    uint8_t err_type = 0;
    uint8_t msg_type = 0;
    uint8_t len = 0;
    uint8_t flags = 0;
    uint8_t data[FRAM_DATA_SIZE];
    uint16_t value_type = 0;
    uint16_t dcdc_type;
    uint32_t can_id;
    bool err = false;
    bool ptp = true;
    std::shared_ptr<DcResponse> rsp_ = nullptr;
    std::mutex mtx_cond_;
    std::condition_variable cond_;
};

}
}