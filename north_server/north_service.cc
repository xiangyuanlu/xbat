#include "north_service.h"
#include "../bats/bat_manager.h"

NorthService *NorthService::m_pInst = nullptr;

NorthService::NorthService() {
    m_pModbusService = NULL;
#ifndef XBAT_X86
    m_pSnmpService = NULL;
#endif
    northTimeout = -1;
}

NorthService::~NorthService() {
    if (m_pModbusService != nullptr) {
        delete m_pModbusService;
        m_pModbusService = nullptr;
    }
#ifndef XBAT_X86
    if (m_pSnmpService != nullptr) {
        delete m_pSnmpService;
        m_pSnmpService = nullptr;
    }
#endif
}

void NorthService::SetNorthTimeout(int to) {
    northTimeout = to;
}

bool NorthService::NorthTimeout() {
    if (m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_TCP || m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_RTU) {
        return m_pModbusService == nullptr ? false : m_pModbusService->NorthTimeout();
    } else if (m_tNorthInterface.iProtocol == NORTH_PROTOCOL_SNMP) {
#ifndef XBAT_X86
        return m_pSnmpService == nullptr ? false : m_pSnmpService->NorthTimeout();
#else
        return false;
#endif
    }

    return false;
}

//设置北向通讯协议
void NorthService::Start() {
    //查询数据库，获取北向接口信息
    BatManager *pBatMng = BatManager::Inst();
    pBatMng->GetNorthInterface(m_tNorthInterface);

    if (m_tNorthInterface.iProtocol == NORTH_PROTOCOL_NONE) {
        m_tNorthInterface.iProtocol = NORTH_PROTOCOL_MODBUS_TCP;
        m_tNorthInterface.iCommunicateType = NORTH_COMMUNICATE_TCP;
        pBatMng->SetNorthInterface(m_tNorthInterface);
    } else {
        stop();
    }

    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_TCP || m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_RTU) {
        if (!CanAccess(m_sModbusConfigFile)) {
            Errorf("startModbusService fail, %s", m_sModbusConfigFile.c_str());
            return;
        }
        if (m_pModbusService == nullptr) {
            m_pModbusService = new ModbusService;
        }
        m_pModbusService->Init(m_sModbusConfigFile);
        m_pModbusService->SetNorthTimeout(northTimeout);
        m_pModbusService->Start();
    } else if (m_tNorthInterface.iProtocol == NORTH_PROTOCOL_SNMP) {
        pBatMng->GetSnmpConfig(m_tSnmp);
        startSnmpService();
    }
    return;
}

E_NORTH_PROTOCOL NorthService::GetNorthProtocol() {
    return m_tNorthInterface.iProtocol;
}

void NorthService::SetSnmpConfigPath(const string &configFile) {
    m_sSnmpConfigFile = configFile;
}

void NorthService::SetModbusConfigPath(const string &configFile) {
    m_sModbusConfigFile = configFile;
}

void NorthService::UpdateValue(const string &resource_id, const string &value) {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
#ifndef XBAT_X86
    if (m_pSnmpService != nullptr) {
        m_pSnmpService->UpdateValue(resource_id, value);
        //更新数据时间戳
        time_t now_time = time(NULL);
        time_t gm_time = now_time;
        tm * tm_local = localtime(&now_time);
        char tempTime[40];
        memset(tempTime, 0, 40);
        sprintf(tempTime, "%d%02d%02dT%02d%02d%02d", tm_local->tm_year + 1900, tm_local->tm_mon + 1, tm_local->tm_mday, tm_local->tm_hour, tm_local->tm_min, tm_local->tm_sec);

        now_time = mktime(tm_local);
        tm * tm_utc = gmtime(&gm_time);
        gm_time = mktime(tm_utc);
        int timezone = (now_time - gm_time) / 3600;
        char tempZ[10];
        memset(tempZ, 0, 10);
        if (timezone >= 0) {
            sprintf(tempZ, "+%02d", timezone);
        } else {
            sprintf(tempZ, "-%02d", 0 - timezone);
        }
        string tStr = tempTime;
        tStr += tempZ;
        m_pSnmpService->UpdateValue("0_0_7", tStr);
    }
#endif
    if (m_pModbusService != nullptr) {
        m_pModbusService->UpdateValue(resource_id, value);
    }
}

void NorthService::DeleteGroup(int group) {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
#ifndef XBAT_X86
    if (m_pSnmpService != nullptr) {
        //m_pSnmpService->DeleteGroup(group);
    }
#endif
    if (m_pModbusService != nullptr) {
        m_pModbusService->DeleteGroup(group);
    }
}

void NorthService::startSnmpService() {
    if (!CanAccess(m_sSnmpConfigFile)) {
        Errorf("startSnmpService fail, %s", m_sSnmpConfigFile.c_str());
        return;
    }

    CJsonObject obj;
    obj.BindFile(m_sSnmpConfigFile);
    list<string> keys = obj.GetKeyList();

    unordered_map<string, string> params;
    for (string key : keys) {
        params[key] = obj(key);
    }
#ifndef XBAT_X86
    if (m_pSnmpService == nullptr) {
        m_pSnmpService = new SnmpService;
    }
    m_pSnmpService->Init(params);
    m_pSnmpService->SetNorthTimeout(northTimeout);
    m_pSnmpService->Start();
#endif
}

void NorthService::stop() {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (m_pModbusService != nullptr) {
        m_pModbusService->Stop();
        delete m_pModbusService;
        m_pModbusService = nullptr;
    }
#ifndef XBAT_X86
    if (m_pSnmpService != nullptr) {
        m_pSnmpService->Stop();
        delete m_pSnmpService;
        m_pSnmpService = nullptr;
    }
#endif
}