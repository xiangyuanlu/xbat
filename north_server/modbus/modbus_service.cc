#include <unistd.h>
#include "modbus_service.h"
#include "../../common/modbus/modbus-private.h"
#include "../north_define.h"
#include "../../bats/bat_manager.h"
#include "../../common/csv/include/csvparser.h"

using namespace std;

ModbusService::ModbusService() {
    m_ctx = nullptr;
    m_bIsThreadRunning = false;
    m_socket = -1;
    lastReqTime=0;
    northTimeout=-1;
    m_byteModel = false;
    m_mpSize = 5;
    m_bInit = false;
    m_ModbusMp = nullptr;
    m_protocol = NORTH_PROTOCOL_NONE;
    thread_count = 0;
    m_init_ivalue = 0;
    m_init_fvalue = -99999;
    m_thread = -1;
}

ModbusService::~ModbusService() {
    m_bIsThreadRunning = false;
    if (m_protocol == NORTH_PROTOCOL_MODBUS_TCP) {
        if (m_socket != -1) {
            close(m_socket);
        }
        for (auto s : m_client_list) {
            if (s != -1) {
                shutdown(s, SHUT_RDWR);
                close(s);
            }
        }
    }

    int i = 0;
    while (thread_count > 0) {
        msleep(1000);
        ++i;
        if (i > 5) {
            Errorf("~ModbusService thread time out.");
            if (m_thread >= 0)
                pthread_cancel(m_thread);
            break;
        }
    }
    if (m_protocol == NORTH_PROTOCOL_MODBUS_RTU) {
        modbus_close(m_ctx);
    }

    modbus_free(m_ctx);
    if (m_ModbusMp != nullptr) {
        modbus_mapping_free(m_ModbusMp);
        m_ModbusMp = nullptr;
    }
    m_ctx = nullptr;
    Errorf("~ModbusService end");
}

void ModbusService::Init(string fpath) {
    if (!LoadCsv(fpath)) {
        Errorf("LoadCsv Error.");
        return;
    }
    //初始化寄存器值
    m_ModbusMp =  modbus_mapping_new(0, 0, m_mpSize, 0);
    for (auto &iter : m_poitMap) {
        if (iter.second.addr > m_mpSize) {
            continue;
        }

        if (iter.second.type == E_INT16) {
            m_ModbusMp->tab_registers[iter.second.addr] = m_init_ivalue;
        } else if (iter.second.type == E_FLOAT) {
            unsigned char* pV = (unsigned char*)&m_init_fvalue;
            char* reg1 = (char*)&m_ModbusMp->tab_registers[iter.second.addr];
            char* reg2 = (char*)&m_ModbusMp->tab_registers[iter.second.addr+1];
            if (m_byteModel) {//小端
                memcpy(reg1+1, pV+3, 1);
                memcpy(reg1, pV+2, 1);
                memcpy(reg2+1, pV+1, 1);
                memcpy(reg2, pV, 1);
            } else {//大端
                memcpy(reg1+1, pV, 1);
                memcpy(reg1, pV+1, 1);
                memcpy(reg2+1, pV+2, 1);
                memcpy(reg2, pV+3, 1);
            }
        }
    }

    //初始化
    map<string, string>::iterator iter = m_staticValueMap.begin();
    map<string, ModbusPoit>::iterator mIter;
    for (iter; iter != m_staticValueMap.end(); iter++) {
        mIter = m_poitMap.find(iter->first);
        if (mIter != m_poitMap.end() && mIter->second.addr < m_mpSize) {
            if (mIter->second.type == E_INT16) {
                m_ModbusMp->tab_registers[mIter->second.addr] = DecStringToInt(iter->second);
            } else if (mIter->second.type == E_FLOAT) {
                float fV = ToFloat(iter->second);
                unsigned char* pV = (unsigned char*)&fV;
                if (m_byteModel) {//小端
                    m_ModbusMp->tab_registers[mIter->second.addr] = (int16_t)pV[2];
                    m_ModbusMp->tab_registers[mIter->second.addr+1] = (int16_t)pV[0];
                } else {//大端
                    m_ModbusMp->tab_registers[mIter->second.addr] = (int16_t)pV[0];
                    m_ModbusMp->tab_registers[mIter->second.addr+1] = (int16_t)pV[2];
                }
            }
        }
    }
    m_bIsThreadRunning = true;
    m_bInit = true;
}

void ModbusService::SetNorthTimeout(int to){
    northTimeout=to;
}
bool ModbusService::NorthTimeout(){
    if(northTimeout<0){
        return false;
    }
    if(lastReqTime<=0) 
    {
        lastReqTime=std::time(nullptr);
        return false;
    }

    uint32_t tmNow=std::time(nullptr);
    if(tmNow-lastReqTime<northTimeout) return false;

    return true;
}

bool ModbusService::Start() {
    T_NorthInterface tNorthInterface;
    BatManager *pBatMng = BatManager::Inst();
    pBatMng->GetNorthInterface(tNorthInterface);
    m_protocol = tNorthInterface.iProtocol;
    if (tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_TCP) {
        T_ModbusTcp tModbusTcp;
        pBatMng->GetModbusTcpConfig(tModbusTcp);
        m_ctx = modbus_new_tcp("0.0.0.0", tModbusTcp.iPort);
        m_socket = modbus_tcp_listen(m_ctx, 1);
        if (m_socket < 0 || m_ctx == nullptr) {
            Errorf("modbus_tcp_listen error");
            return false;
        }

        auto acpHandler = [&]() {
            this->TcpAccept();
        };
        thread th(acpHandler);
        m_thread = th.native_handle();
        th.detach();
        thread_count++;
        return true;
    } else if (tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_RTU) {
        T_ModbusRtu tModbusRtu;
        pBatMng->GetModbusRtuConfig(tModbusRtu);
        m_ctx = modbus_new_rtu("/dev/ttyS2", tModbusRtu.iBaudRate, 'N', 8, 1);
        modbus_set_slave(m_ctx, tModbusRtu.iSlaveAddr);
        int rc = modbus_connect(m_ctx);
        if (rc == -1) {
            Errorf("Unable to connect %s", modbus_strerror(errno));
            modbus_free(m_ctx);
            return false;
        }
        auto recHandler = [&](modbus_t *ctx) {
            this->ReceiveData(ctx);
        };
        std::thread th(recHandler, m_ctx);
        m_thread = th.native_handle();
        th.detach();
        thread_count++;
        return true;
    }

    Errorf("InitModbus error, protocol=%d", tNorthInterface.iProtocol);
    return false;
}

void ModbusService::Stop() {
    m_bIsThreadRunning = false;
}

void ModbusService::TcpAccept() {
    while (m_bIsThreadRunning) {
        if (m_ctx == nullptr) {
            break;
        }
        int s = modbus_tcp_accept(m_ctx, &m_socket);
        if (!m_bIsThreadRunning) {
            break;
        }
        if (s != -1) {
            m_client_list.push_back(s);
            auto recHandler = [&](modbus_t *ctx) {
                this->ReceiveData(ctx);
            };
            thread th(recHandler, m_ctx);
            th.detach();
            thread_count++;
        }
        msleep(100);
    }
    thread_count--;
    m_thread = -1;
}

void ModbusService::ReceiveData(modbus_t *ctx) {
    modbus_t mCtx = *ctx;
    Errorf("ModbusService ReceiveData thread start, s=%d", mCtx.s);
    int s = mCtx.s;
    int rc = -1;
    uint8_t buff[MODBUS_TCP_MAX_ADU_LENGTH];
    while (m_bIsThreadRunning) {
        memset(buff, 0, MODBUS_TCP_MAX_ADU_LENGTH);
        do {
            rc = modbus_receive(&mCtx, buff);
            /* Filtered queries return 0 */
        } while (rc == 0 && m_bIsThreadRunning);

        if (!m_bIsThreadRunning) {
            thread_count--;
            Errorf("ModbusService ReceiveData thread stop, s=%d", mCtx.s);
            return;
        }
        if (rc == -1 && errno != EMBBADCRC) {
            if (m_bIsThreadRunning && m_protocol == NORTH_PROTOCOL_MODBUS_TCP) {
                break;
            } else {
                continue;
            }
        }
        //处理接收到的数据并返回
        lastReqTime=std::time(nullptr);
        modbus_reply(&mCtx, buff, rc, m_ModbusMp);
        //发送完毕后等5ms
        msleep(5);
    }
    if (m_bIsThreadRunning && m_protocol == NORTH_PROTOCOL_MODBUS_TCP) {
        list<int>::iterator iter = m_client_list.begin();
        for (; iter != m_client_list.end(); iter++) {
            if (*iter == mCtx.s) {
                m_client_list.erase(iter);
                break;
            }
        }
    }

    thread_count--;
    Errorf("ModbusService ReceiveData thread end, s=%d", mCtx.s);
}

bool ModbusService::LoadCsv(string fpath) {
    std::vector<string> vctResult;
    CsvParser *csvparser = CsvParser_new(fpath.c_str(), ",", 1);
    if (csvparser == nullptr) {
        return false;
    }
    const CsvRow *header = CsvParser_getHeader(csvparser);
    if (header == NULL) {
        Errorf("LoadCsv error:%s", CsvParser_getErrorMessage(csvparser));
        CsvParser_destroy(csvparser);
        return false;
    }

    CsvParser_getFields(header);
    CsvRow *row;
    int i_line = 1;
    while ((row = CsvParser_getRow(csvparser)) ) {
        const char **rowFields = CsvParser_getFields(row);//测点名称,测点ID,寄存器号,数据类型,单位,测点类型,预处理,描述,模式,初始值I,初始值F
        if (rowFields == nullptr) {
            CsvParser_destroy_row(row);
            row = nullptr;
            break;
        }
        auto checkData = [&](const char *c, string &s) {
            if (c == nullptr) {
                return false;
            }
            s = c;
            return true;
        };
        //添加单节电池状态表
        string resource_id = "";
        string addr = "";
        string value_type = "";
        string poit_type = "";
        string poit_value = "";
        if (!checkData(rowFields[1], resource_id)) break;
        if (!checkData(rowFields[2], addr)) break;
        if (!checkData(rowFields[3], value_type)) break;
        if (!checkData(rowFields[5], poit_type)) break;
        if (!checkData(rowFields[6], poit_value)) break;

        if (resource_id.size() == 0) {
            CsvParser_destroy_row(row);
            continue;
        }

        ModbusPoit mp;
        mp.addr = DecStringToInt(addr);
        if (value_type == "float") {
            mp.type = E_FLOAT;
        } else if (value_type == "int16"){
            mp.type = E_INT16;
        } else {
            mp.type = E_INT16;
        }

        m_poitMap[resource_id] = mp;
        m_mpSize = mp.addr > m_mpSize ?  mp.addr : m_mpSize;

        if (poit_type == "static") {
            m_staticValueMap[resource_id] = poit_value;
        }

        if (i_line == 1) {
            string mStr = "";
            checkData(rowFields[8], mStr);
            if (ContainString(mStr, "小")) {
                m_byteModel = true;
            } else {
                m_byteModel = false;
            }

            checkData(rowFields[9], mStr);
            if (mStr.size() != 0) {
                m_init_ivalue = DecStringToInt(mStr);
            }
            checkData(rowFields[10], mStr);
            if (mStr.size() != 0) {
                m_init_fvalue = ToFloat(mStr);
            }
        }
        i_line++;
        CsvParser_destroy_row(row);
    }
    CsvParser_destroy(csvparser);
    return true;
}

bool ModbusService::UpdateValue(const string &resource_id, const string &value) {
    if (!m_bInit) {
        return m_bInit;
    }
    map<string, ModbusPoit>::iterator iter = m_poitMap.find(resource_id);
    if (iter == m_poitMap.end() || iter->second.addr > m_mpSize) {
        return false;
    }
    if (iter->second.type == E_INT16) {
        m_ModbusMp->tab_registers[iter->second.addr] = DecStringToInt(value);
    } else if (iter->second.type == E_FLOAT) {
        string vStr = value;
        float fV = ToFloat(vStr);
        unsigned char* pV = (unsigned char*)&fV;
        char* reg1 = (char*)&m_ModbusMp->tab_registers[iter->second.addr];
        char* reg2 = (char*)&m_ModbusMp->tab_registers[iter->second.addr+1];
        if (m_byteModel) {//小端
            memcpy(reg1+1, pV+3, 1);
            memcpy(reg1, pV+2, 1);
            memcpy(reg2+1, pV+1, 1);
            memcpy(reg2, pV, 1);
        } else {//大端
            memcpy(reg1+1, pV, 1);
            memcpy(reg1, pV+1, 1);
            memcpy(reg2+1, pV+2, 1);
            memcpy(reg2, pV+3, 1);
        }
    }
    return true;
}

void ModbusService::DeleteGroup(int group) {
    if (!m_bInit) {
        return;
    }
    string gStr = to_string(group+1) + "_";
    for (auto &iter : m_poitMap) {
        if (iter.second.addr > m_mpSize) {
            continue;
        }

        if (!StringStartWith(iter.first, gStr)) {
            continue;
        }
        if (iter.second.type == E_INT16) {
            m_ModbusMp->tab_registers[iter.second.addr] = m_init_ivalue;
        } else if (iter.second.type == E_FLOAT) {
            unsigned char* pV = (unsigned char*)&m_init_fvalue;
            char* reg1 = (char*)&m_ModbusMp->tab_registers[iter.second.addr];
            char* reg2 = (char*)&m_ModbusMp->tab_registers[iter.second.addr+1];
            if (m_byteModel) {//小端
                memcpy(reg1+1, pV+3, 1);
                memcpy(reg1, pV+2, 1);
                memcpy(reg2+1, pV+1, 1);
                memcpy(reg2, pV, 1);
            } else {//大端
                memcpy(reg1+1, pV, 1);
                memcpy(reg1, pV+1, 1);
                memcpy(reg2+1, pV+2, 1);
                memcpy(reg2, pV+3, 1);
            }
        }
    }

}
