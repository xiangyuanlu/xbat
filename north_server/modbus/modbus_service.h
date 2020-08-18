#ifndef XBAT_MODBUSMANAGER_H
#define XBAT_MODBUSMANAGER_H
#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <modbus.h>
#include <sys/socket.h>
#include <thread>
#include <map>
#include <mutex>
#include "modbus_define.h"
#include "lib/excel/excel_reader.h"
extern "C" {
#include "../../common/modbus/modbus.h"
};

enum E_POIT_TYPE {
    E_INT16 = 0,
    E_FLOAT = 1,
};


struct ModbusPoit {
    unsigned short addr;  //寄存器地址
    E_POIT_TYPE type;  //数据类型
};

class ModbusService{
public:
    ModbusService();
    ~ModbusService();

    void Init(string fpath);
    bool Start();
    void Stop();
    bool UpdateValue(const string &resource_id, const string &value);

	bool NorthTimeout();
	void SetNorthTimeout(int to);

	void DeleteGroup(int group);
private:
    void TcpAccept();
    void ReceiveData(modbus_t *ctx);
    bool LoadCsv(string fpath);


    uint32_t lastReqTime;
    int northTimeout;
    modbus_t *m_ctx;
    modbus_mapping_t * m_ModbusMp;
    int m_mpSize;//寄存器数量
    map<string, ModbusPoit> m_poitMap;
    map<string, string> m_staticValueMap;
    bool m_bIsThreadRunning;
    int m_socket;
    mutex m_mutex;
    bool m_byteModel;//字节顺序，true 小端， false 大端
    bool m_bInit;
    E_NORTH_PROTOCOL m_protocol;
    list<int> m_client_list;
    int thread_count;
    int m_init_ivalue;
    float m_init_fvalue;
    pthread_t m_thread;
};


#endif