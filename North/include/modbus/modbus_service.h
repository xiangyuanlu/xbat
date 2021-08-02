#pragma once
#include <string.h>
#include <map>
#include <mutex>
#include <North.h>
#include <list>
#include <atomic>
#include <modbus.h>
#include "modbus-private.h"

namespace Xbat {
namespace XNorth {

enum E_POIT_TYPE {
    E_INT16 = 0,
    E_FLOAT = 1,
};

struct ModbusPoit {
    std::string resource_id;
    E_POIT_TYPE type;  //数据类型
    std::string staticValue = "";
};

class ModbusService : public North {
public:
    ModbusService(int port, int byteModel);

    ModbusService(int addr, std::string com, int baudrate,
            std::string dataFormat, int byteModel);

    ~ModbusService();

    int Start();

    int Stop();

    int GetLastNorthTime();

private:

    void TcpAccept();

    void ReceiveData(modbus_t *ctx);

    int ModbusReply(const uint8_t *req, uint8_t *resp, int req_length);

    int responseException(sft_t *sft, int exception_code, uint8_t *rsp, unsigned int to_flush);

    void InitMobusRegister();

    std::string m_protocol;//协议名称
    int m_byteModel;//字节顺序，0:CDAB 1:DCBA 2:ABCD 3:BADC

    int m_socket;
    int m_port;//modbus tcp 端口号

    std::string m_com;
    int m_addr;
    int m_baudrate;
    std::string m_dataFormat;

    std::atomic<int> m_threadRunning{0};
    std::list<int> m_socketList;
    bool m_bIsThreadRunning;

    modbus_t *m_ctx;
    std::map<int, ModbusPoit> m_MetricMap;

    int lastNorthTime_;
};

}
}