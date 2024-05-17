#pragma once

#include <string>
#include <linux/can.h>
#include <memory>
namespace Xbat {
namespace Util {

    const uint8_t FRAM_DATA_SIZE = 64;
    enum SocketMode
    {
        MODE_CAN_MTU = CAN_MTU,
        MODE_CANFD_MTU = CANFD_MTU
    };

    class CanFrame
    {
    private:
        uint8_t dst_id = 0;
        uint8_t src_id = 0;
        uint8_t err_type = 0;
        uint8_t req_msg_type = 0;
        uint8_t rsp_msg_type = 0;
        uint8_t len = 0;
        uint8_t flags = 0;
        uint8_t data[FRAM_DATA_SIZE];
        uint16_t value_type = 0;
        uint32_t can_id;
        bool is_req = true;
        bool err = false;
        std::shared_ptr<CanFrame> rsp;

    public:
        CanFrame(uint8_t s_id, uint8_t d_id, uint8_t m_type, uint16_t v_type, uint8_t* buf, uint8_t blen);
        CanFrame(uint32_t c_id, uint8_t* buf, uint8_t blen);
        CanFrame(const CanFrame &) = delete;
        CanFrame & operator=(const CanFrame &) = delete;
        // src dst msg_type val_type
        uint64_t GetFrameId();
        uint64_t GetPairFrameId();
        uint32_t GetCanId();
        uint8_t GetData(uint8_t* buf);
        void SetRsp(std::shared_ptr<CanFrame> rp);
        uint8_t GetSrcAddr();
        uint8_t GetDstAddr();
    };

    struct CanFrameSocket
    {
        uint32_t can_id;
        uint8_t len = 0;
        uint8_t data[FRAM_DATA_SIZE];
    };

    enum SocketCanStatus
    {
        STATUS_OK = 1 << 0,
        STATUS_SOCKET_CREATE_ERROR = 1 << 2,
        STATUS_INTERFACE_NAME_TO_IDX_ERROR = 1 << 3,
        STATUS_MTU_ERROR = 1 << 4, /// maximum transfer unit
        STATUS_CANFD_NOT_SUPPORTED = 1 << 5, /// Flexible data-rate is not supported on this interface
        STATUS_ENABLE_FD_SUPPORT_ERROR = 1 << 6, /// Error on enabling fexible-data-rate support
        STATUS_WRITE_ERROR = 1 << 7,
        STATUS_READ_ERROR = 1 << 8,
        STATUS_BIND_ERROR = 1 << 9,
    };

    class SocketCan
    {
    public:
         SocketCan();
         SocketCan(const SocketCan &) = delete;
         SocketCan & operator=(const SocketCan &) = delete;
         SocketCanStatus Open(const std::string & can_interface, int32_t read_timeout_ms = 10, SocketMode mode = MODE_CAN_MTU);
         SocketCanStatus Write(const CanFrameSocket &can_frm);
         SocketCanStatus Read(CanFrameSocket &can_frm);
         SocketCanStatus Close();
         const std::string & InterfaceName() const;
         ~SocketCan();
    private:
        int m_socket = -1;
        int32_t m_read_timeout_ms = 3;
        std::string m_interface;
        SocketMode m_socket_mode;
    };
}
}