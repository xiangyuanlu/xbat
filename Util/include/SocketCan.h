#pragma once

#include <string>
#include <linux/can.h>
#include <memory>

namespace Xbat {
#define PTP_MASK     0x00080000
#define SRC_ADD_MASK  0x000007F8
#define DST_ADD_MASK  0x0007F800
#define DST_SRC_ADD_MASK 0x0007FFF8
namespace Util {

    const uint8_t FRAM_DATA_SIZE = 64;
    enum SocketMode
    {
        MODE_CAN_MTU = CAN_MTU,
        MODE_CANFD_MTU = CANFD_MTU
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