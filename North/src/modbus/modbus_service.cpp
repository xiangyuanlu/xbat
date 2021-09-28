#include "modbus_service.h"
#include <XbatDefine.h>
#include <spdlog/spdlog.h>
#include <thread>
#include <sys/socket.h>
#include <Monitor/MetricManager.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <ConfigSystem.h>

using namespace std;
using defer = std::shared_ptr<void>;

namespace Xbat {
namespace XNorth {

ModbusService::ModbusService(int port, int byteModel) {
    protocol_ = N_Modbus_TCP;
    byteModel_ = byteModel;
    ctx_ = nullptr;
    bThreadRunning_ = true;
    port_ = port;
    lastNorthTime_ = 0;
    checkWhiteList_ = 0;
}

ModbusService::ModbusService(int addr, std::string com, int baudrate,
              std::string dataFormat, int byteModel) {
    protocol_ = N_Modbus_RTU;
    byteModel_ = byteModel;
    ctx_ = nullptr;
    bThreadRunning_ = true;
    com_ = com;
    m_addr = addr;
    baudrate_ = baudrate;
//    m_dataFormat = dataFormat;
    lastNorthTime_ = 0;
    checkWhiteList_ = 0;
    port_ = -1;
}

ModbusService::~ModbusService() {

}

int ModbusService::Start() {
    InitMobusRegister();
    if (protocol_ == N_Modbus_TCP) {
        socket_ = -1;
        ctx_ = modbus_new_tcp("0.0.0.0", port_);
        socket_ = modbus_tcp_listen(ctx_, 3);
        if (socket_ < 0 || ctx_ == nullptr) {
            SPDLOG_ERROR("modbus_tcp_listen error, port:{0}", port_);
            return -1;
        }

        auto acpHandler = [&]() {
            this->TcpAccept();
        };
        thread th(acpHandler);
        th.detach();
    } else if (protocol_ == N_Modbus_RTU) {
        ctx_ = modbus_new_rtu(com_.c_str(), baudrate_, 'N', 8, 1);
        modbus_set_slave(ctx_, m_addr);
        int rc = modbus_connect(ctx_);
        if (rc == -1) {
            SPDLOG_ERROR("Unable to open com {0}", com_.c_str());
            modbus_free(ctx_);
            return -2;
        }
        auto recHandler = [&](modbus_t *ctx) {
            this->ReceiveData(ctx, "");
        };
        std::thread th(recHandler, ctx_);
        th.detach();
    }

    SPDLOG_INFO("InitModbus successed, protocol:{0} ", protocol_.c_str());
    return 0;
}


int ModbusService::Stop() {
    bThreadRunning_ = false;
    //停止线程
    for (int i = 0; i < 10; i++) {
        std::this_thread::sleep_for(500ms);
        if (threadRunning_.load() <= 0) {
            break;
        }
    }
    //关闭socket
    if (protocol_ == N_Modbus_TCP) {
        if (socket_ != -1) {
            close(socket_);
        }
//        for (auto s : socketList_) {
//            if (s != -1) {
//                shutdown(s, SHUT_RDWR);
//                close(s);
//            }
//        }
    }

    //释放
    if (protocol_ == N_Modbus_RTU) {
        modbus_close(ctx_);
    }

    modbus_free(ctx_);

    ctx_ = nullptr;
    SPDLOG_ERROR("~ModbusService end.");

    return 0;
}

void ModbusService::InitMobusRegister() {
    auto addMetric = [&](string id, int addr, string value_type, string value) {
        ModbusPoit mp;
        mp.resource_id = id;
        if (value_type == "float") {
            mp.type = E_FLOAT;
        } else {
            mp.type = E_INT16;
        }
        mp.staticValue = value;

        metricMap_[addr] = mp;
    };

    int addr = 1;
    //添加网关测点
    addMetric("0_0_1", addr, "float", "");//电池容量
    addr+=2;
    addMetric("0_0_2", addr++, "int16", "");//剩余时间
    addMetric("0_0_3", addr++, "int16", "");//电池巡检仪故障 0:正常 1:故障
    addMetric("0_0_4", addr++, "int16", "");//继电器状态 0:断开 1:闭合
    addMetric("0_0_5", addr, "float", "");//环境温度1
    addr+=2;
    addMetric("0_0_6", addr, "float", "");//环境温度1
    addr+=2;

    //添加组测点
    for (int i = 1; i <= XBAT_MAX_GROUP_NUM; i++) {
        string id = to_string(i) + "_0_";
        addMetric(id + "0", addr++, "int16", to_string(i));//组号
        addMetric(id + "1", addr++, "int16", "");//内阻模块数量
        addMetric(id + "2", addr, "float", "");//组电压
        addr+=2;
        addMetric(id + "3", addr, "float", "");//组电流
        addr+=2;
        addMetric(id + "4", addr, "float", "");//剩余容量
        addr+=2;
        addMetric(id + "5", addr++, "int16", "");//剩余时间
        addMetric(id + "6", addr++, "int16", "");//充电电流过高 0:正常 1:报警
        addMetric(id + "7", addr++, "int16", "");//放电电流过高 0:正常 1:报警
        addMetric(id + "8", addr++, "int16", "");//电压不均 0:正常 1:报警
        addMetric(id + "9", addr++, "int16", "");//内阻不均 0:正常 1:报警

        //添加电池模块测点
        for (int j = 1; j < 255; j++) {
            id = to_string(i) + "_" + to_string(j) + "_";
            addMetric(id + "1", addr, "float", "");//电压
            addr+=2;
            addMetric(id + "2", addr, "float", "");//内阻
            addr+=2;
            addMetric(id + "3", addr, "float", "");//温度
            addr+=2;
        }
    }

}

void ModbusService::TcpAccept() {
    threadRunning_++;
    defer _(nullptr, std::bind([&] { threadRunning_--; }));
    while (bThreadRunning_) {
        if (ctx_ == nullptr) {
            break;
        }

        int s = modbus_tcp_accept(ctx_, &socket_);
        if (!bThreadRunning_) {
            break;
        }
        if (s != -1) {
            //获取对方ip，检查是否符合白名单
            struct sockaddr client;
            string ip = "";
            socklen_t len = sizeof(client);
            if (getpeername(s, (sockaddr*)&client, &len) == 0) {
                struct sockaddr_in *sin = (struct sockaddr_in *)(&client);
                char addr_buff[INET_ADDRSTRLEN] = {0};
                void *temp = &(sin->sin_addr);
                if (inet_ntop(AF_INET, temp, addr_buff, INET_ADDRSTRLEN) != nullptr) {
                    ip = addr_buff;
                }
            }

            if (ip != "" && Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(ip) == 0) {
//                socketList_.push_back(s);
                auto recHandler = [&](modbus_t *ctx, string sip) {
                    this->ReceiveData(ctx, sip);
                };
                thread th(recHandler, ctx_, ip);
                th.detach();
            } else {
                close(s);//注意查看句柄释放
            }
        }
        this_thread::sleep_for(100ms);
    }
}

void ModbusService::ReceiveData(modbus_t *ctx, string ip) {
    threadRunning_++;
    defer _(nullptr, std::bind([&] { threadRunning_--; }));

    modbus_t mCtx = *ctx;
    SPDLOG_INFO("ModbusService ReceiveData thread start, s={0}", mCtx.s);

    int rc;
    uint8_t buff[260];
    uint8_t rsp[260];

    while (bThreadRunning_) {
        if (port_ > 0 && checkWhiteList_ < threadRunning_-1 && ip != "") {
           if (Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(ip) != 0) {
               break;
           }
        }
        do {
            rc = modbus_receive(&mCtx, buff);
            /* Filtered queries return 0 */
        } while (rc == 0 && bThreadRunning_);
        lastNorthTime_ = std::time(nullptr);

        if (!bThreadRunning_) {
            break;
        }
        if (rc == -1 && errno != EMBBADCRC) {
            if (protocol_ == N_Modbus_TCP) {
                break;
            } else {
                continue;
            }
        }
        //处理接收到的数据并返回
//        lastReqTime = std::time(nullptr);

        int rLen = ModbusReply(buff, rsp, rc);
        if (rLen) {
            if (protocol_ == N_Modbus_RTU) {
                write(mCtx.s, rsp, rLen);
            } else {
                send(mCtx.s, (const char *)rsp, rLen, MSG_NOSIGNAL);
            }
        }
        //发送完毕后等5ms
        this_thread::sleep_for(5ms);
    }
//    if (m_bIsThreadRunning && m_protocol == N_Modbus_TCP) {
//        list<int>::iterator iter = socketList_.begin();
//        for (; iter != socketList_.end(); iter++) {
//            if (*iter == mCtx.s) {
//                socketList_.erase(iter);
//                break;
//            }
//        }
//    }
    close(mCtx.s);//TODO 检查多次连接断开，句柄是否释放
    SPDLOG_INFO("ModbusService ReceiveData thread end, s={0}", mCtx.s);
}

int ModbusService::ModbusReply(const uint8_t *req, uint8_t *rsp, int req_length) {
    if (ctx_ == nullptr) {
        return 0;
    }

    auto& mMng = MetricManager::GetInstance();
    int rsp_length = 0;
    sft_t sft;

    int offset = modbus_get_header_length(ctx_);
    int slave = req[offset - 1];
    int function = req[offset];
    uint16_t address = (req[offset + 1] << 8) + req[offset + 2];

    sft.slave = slave;
    sft.function = function;
    sft.t_id = ctx_->backend->prepare_response_tid(req, &req_length);

    if (protocol_ == N_Modbus_RTU && slave == MODBUS_BROADCAST_ADDRESS) {
        return 0;//广播且不是本地址数据，不做处理
    }
    /* Data are flushed on illegal number of values errors. */
    switch (function) {
        case MODBUS_FC_READ_HOLDING_REGISTERS:
        case MODBUS_FC_READ_INPUT_REGISTERS: {
            const char *const name = function == 0x04 ? "read_input_registers" : "read_registers";
            int nb = (req[offset + 3] << 8) + req[offset + 4];//取寄存器数量
            if (nb < 1 || MODBUS_MAX_READ_REGISTERS < nb) {
                rsp_length = responseException(&sft, MODBUS_EXCEPTION_ILLEGAL_DATA_VALUE, rsp, TRUE);
            } else {
                rsp_length = ctx_->backend->build_response_basis(&sft, rsp);
                rsp[rsp_length++] = nb << 1;
                for (int i = address; i < address + nb;) {
                    bool isFloat = false;
                    int iv = -9999;
                    float fv = INIT_DATA_VALUE;
                    auto mp = metricMap_.find(i);
                    if (mp != metricMap_.end()) {
                        if (mp->second.staticValue.size() > 0) {//表格中默认值
                            iv = atoi(mp->second.staticValue.c_str());
                        } else {//查找对应测点值
                            auto mt = mMng.GetMetric(mp->second.resource_id);
                            if (mt) {
                                if (mp->second.type == E_FLOAT) {
                                    fv = mt->ValueFloat();
                                    isFloat = true;
                                } else {
                                    iv = mt->ValueInt();
                                }
                            }
                        }
                    }

                    if (isFloat) {
                        uint16_t ut[2];
                        int len = sizeof(uint16_t) * 2;
                        switch (byteModel_) {
                            case 0:
                                modbus_set_float_abcd(fv, ut);
                                break;
                            case 1:
                                modbus_set_float_badc(fv, ut);
                                break;
                            case 2:
                                modbus_set_float_cdab(fv, ut);
                                break;
                            case 3:
                            default:
                                modbus_set_float_dcba(fv, ut);
                                break;

                        }
                        memcpy((void *) (rsp+rsp_length), ut, len);
                        rsp_length += len;
                        i += 2;
                    } else {
                        rsp[rsp_length++] = iv >> 8;
                        rsp[rsp_length++] = iv & 0xFF;
                        i++;
                    }
                }
            }
        }
            break;

        case MODBUS_FC_WRITE_SINGLE_REGISTER:
            //TODO write metric
            break;

        case MODBUS_FC_WRITE_MULTIPLE_REGISTERS:
            break;

        default:
            break;

    }

    rsp_length = ctx_->backend->send_msg_pre(rsp, rsp_length);
    return rsp_length;
}

int ModbusService::responseException(sft_t *sft, int exception_code, uint8_t *rsp,
                              unsigned int to_flush) {
    int rsp_length;

    /* Flush if required */
    if (to_flush) {
        //_sleep_response_timeout(ctx);
        //modbus_flush(ctx);
    }

    /* Build exception response */
    sft->function = sft->function + 0x80;
    rsp_length = ctx_->backend->build_response_basis(sft, rsp);
    rsp[rsp_length++] = exception_code;

    return rsp_length;
}

int ModbusService::GetLastNorthTime() {
    return lastNorthTime_;
}

void ModbusService::CheckIPWhiteList() {
    checkWhiteList_ = 0;
}
}
}