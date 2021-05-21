#include "north_service.h"
#include "../bats/bat_manager.h"

NorthService *NorthService::m_pInst = nullptr;

NorthService::NorthService() {
    m_pModbusService = nullptr;
    northTimeout = -1;
}

NorthService::~NorthService() {
    if (m_pModbusService != nullptr) {
        delete m_pModbusService;
        m_pModbusService = nullptr;
    }
}

void NorthService::SetNorthTimeout(int to) {
    northTimeout = to;
}

bool NorthService::NorthTimeout() {
    if (m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_TCP || m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_RTU) {
        return m_pModbusService == nullptr ? false : m_pModbusService->NorthTimeout();
    }
    return false;
}

//设置北向通讯协议
void NorthService::Start() {
    //查询数据库，获取北向接口信息
    BatManager *pBatMng = BatManager::Inst();
    pBatMng->GetNorthInterface(m_tNorthInterface);

    m_tNorthInterface.iProtocol = NORTH_PROTOCOL_MODBUS_TCP;
    m_tNorthInterface.iCommunicateType = NORTH_COMMUNICATE_TCP;
    pBatMng->SetNorthInterface(m_tNorthInterface);

    stop();

    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_TCP || m_tNorthInterface.iProtocol == NORTH_PROTOCOL_MODBUS_RTU) {
        if (!CanAccess(m_sModbusConfigFile)) {
            Errorf("startModbusService fail, %s", m_sModbusConfigFile.c_str());
            return;
        }
        if (m_pModbusService != nullptr) {
            m_pModbusService = new ModbusService;
        }
        m_pModbusService->Init(m_sModbusConfigFile);
        m_pModbusService->SetNorthTimeout(northTimeout);
        m_pModbusService->Start();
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
    if (m_pModbusService != nullptr) {
        m_pModbusService->UpdateValue(resource_id, value);
    }
}

void NorthService::DeleteGroup(int group) {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (m_pModbusService != nullptr) {
        m_pModbusService->DeleteGroup(group);
    }
}

void NorthService::startSnmpService() {

}

void NorthService::stop() {
    std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
    if (m_pModbusService != nullptr) {
        cout<<"delete modbus.."<<endl;
        m_pModbusService->Stop();
        delete m_pModbusService;
        m_pModbusService = nullptr;
    }
}