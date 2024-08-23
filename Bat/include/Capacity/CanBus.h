#pragma once

#include "SocketCan.h"
#include "DcRequest.h"
#include <unordered_map>
#include <vector>
#include "concurrentqueue.h"
#include <queue>
#include <atomic>
#include <thread>

namespace Xbat {
namespace Capacity {

class CanBus{
public:
    CanBus(std::string &name);
    Util::SocketCanStatus Open();
    ~CanBus();

private:
    CanBus(const CanBus &) = delete;
    CanBus &operator=(const CanBus &) = delete;

public:
    std::shared_ptr<DcRequest> QuerySync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen);
    std::shared_ptr<DcRequest> QueryAsync(uint16_t dc_type, uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen);
    std::shared_ptr<DcRequest> FindReq(uint64_t pair_id);
    void RmReq(uint64_t pair_id);

    void RetrySync(std::shared_ptr<DcRequest> req);

private:
    uint32_t can_id;
    uint8_t len = 0;
    uint8_t data[FRAM_DATA_SIZE];
    void RecvLoop();
    void workLoop();
    //send req in prio_low & prio_hig
    void SendLoop();
    void ProcessRsp();
    std::string can_name;
    std::shared_ptr<Util::SocketCan> socket_can_ = nullptr;

    std::mutex mtx_reqs_;
    std::unordered_map<uint64_t, std::shared_ptr<DcRequest>> req_frms_;
    moodycamel::ConcurrentQueue<std::shared_ptr<DcResponse>> rsp_frms_;

    std::mutex mutex_low_;
    std::queue<std::weak_ptr<DcRequest>> prio_low_;
    std::mutex mutex_hig_;
    std::queue<std::weak_ptr<DcRequest>> prio_hig_;
    std::atomic<bool> running = true;
    std::vector<std::thread> threads_;
};

}
}