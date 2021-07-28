#pragma once
#include <string.h>
#include <map>
#include <mutex>
#include <modbus.h>
#include "modbus_define.h"

namespace Xbat {
namespace North {

enum E_POIT_TYPE {
    E_INT16 = 0,
    E_FLOAT = 1,
};

struct ModbusPoit {
    unsigned short addr;  //寄存器地址
    E_POIT_TYPE type;  //数据类型
};

class ModbusService {
public:
    ModbusService(std::string protocol);

    ~ModbusService();



private:
    void TcpAccept();

    void ReceiveData(modbus_t *ctx);

    bool LoadCsv(std::string fpath);

    std::string m_protocol;

    uint32_t lastReqTime;
    int northTimeout;
    modbus_t *m_ctx;
    modbus_mapping_t *m_ModbusMp;
    int m_mpSize;//寄存器数量
    std::map<std::string, ModbusPoit> m_poitMap;
    std::map<std::string, std::string> m_staticValueMap;
    bool m_bIsThreadRunning;
    int m_socket;
    std::mutex m_mutex;
    bool m_byteModel;//字节顺序，true 小端， false 大端
    bool m_bInit;
    std::list<int> m_client_list;
    int thread_count;
    int m_init_ivalue;
    float m_init_fvalue;
    pthread_t m_thread;
};

}
}