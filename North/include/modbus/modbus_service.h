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
    E_INT32 = 1,
    E_FLOAT = 2,
    E_INT32_H = 3,
    E_INT32_L = 4,
    E_FLOAT_H = 5,
    E_FLOAT_L = 6,
};

class ModbusPoit {
public:
    std::string resource_id;
    E_POIT_TYPE type;  //数据类型
    std::string staticValue = "";
};

class ModbusService : public North {
public:
    ModbusService(int port, int byteModel);//port 监听端口号， byteModel：浮点数字节顺序 0:CDAB 1:DCBA 2:ABCD 3:BADC
    //param special refers reg_addr = [group, addr], otherwise reg_addr = addr
    ModbusService(int addr, std::string com, int baudrate,
            std::string dataFormat, int byteModel, bool special = false);

    ~ModbusService();

    int Start();

    int Stop();

    int GetLastNorthTime();

    void CheckIPWhiteList();

private:

    void TcpAccept();

    void ReceiveData(modbus_t *ctx, std::string ip);

    int ModbusReply(const uint8_t *req, int req_length, uint8_t *resp);

    int responseException(sft_t *sft, int exception_code, uint8_t *rsp, unsigned int to_flush);

    void InitMobusRegister();

    bool LoadCsv(std::string fpath);

    std::string protocol_;//协议名称
    int byteModel_;//字节顺序，0:CDAB 1:DCBA 2:ABCD 3:BADC

    int socket_;
    int port_;//modbus tcp 端口号

    std::string com_;
    int m_addr;
    int baudrate_;

    std::atomic<int> threadRunning_{0};
    std::list<int> socketList_;
    std::atomic<bool> bThreadRunning_;
    pthread_t thRecvHandle = 0;

    modbus_t *ctx_;
    std::map<int, ModbusPoit> metricMap_Code03_;
    std::map<int, ModbusPoit> metricMap_Code04_;

    int lastNorthTime_;
    int checkWhiteList_;
};

}
}