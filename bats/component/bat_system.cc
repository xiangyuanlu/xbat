#include "bat_system.h"
XBatSystem::XBatSystem() {
    m_pTableWhiteList = nullptr;
    m_pTableXbusInfo = nullptr;
    m_db = XBatDb::Inst(DB_CONFIG);
    init();
}

XBatSystem::~XBatSystem() {

}

void XBatSystem::init() {
    m_pTableWhiteList = dynamic_cast<TableWhiteList *>(m_db->GetTable(TABLE_WhiteList));
    m_pTableXbusInfo = dynamic_cast<TableXbusInfo *>(m_db->GetTable(TABLE_XbusInfo));
    m_pTableXbusInfo->Get(m_tXbusInfo);
}

bool XBatSystem::GetWhiteList(std::vector<T_WhiteList> &vctWhiteList) {
    return  m_pTableWhiteList->GetList(vctWhiteList);
}
bool XBatSystem::GetWhiteList(std::vector<T_WhiteList> &vctWhiteList, int pageStart, int pageSize, int& iTotal) {
    return m_pTableWhiteList->GetList(vctWhiteList, pageStart, pageSize, iTotal);
}

bool XBatSystem::SetWhiteList(T_WhiteList tWhiteList) {
    return m_pTableWhiteList->Set(tWhiteList);
}

bool XBatSystem::DelWhiteList(T_WhiteList tWhiteList) {
    return m_pTableWhiteList->Delete(tWhiteList);
}

bool XBatSystem::DelAllWhiteList() {
    return m_pTableWhiteList->DeleteAll();
}

bool XBatSystem::GetXbusInfo(T_XbusInfo &tXbusInfo) {
    tXbusInfo = m_tXbusInfo;
    return true;
}

bool XBatSystem::SetXbusInfo(T_XbusInfo tXbusInfo) {
    m_tXbusInfo = tXbusInfo;
    return m_pTableXbusInfo->Set(m_tXbusInfo);
}

/*---------------------------North-----------------------------*/
XBatNorth::XBatNorth() {
    m_pTableNorthInterface = nullptr;
    m_pTableSnmp = nullptr;
    m_pTableModbusTcp = nullptr;
    m_pTableModbusRtu = nullptr;
    m_db = XBatDb::Inst(DB_CONFIG);
    init();
}

XBatNorth::~XBatNorth() {
}

void XBatNorth::init() {
    m_pTableNorthInterface = dynamic_cast<TableNorthInterface *>(m_db->GetTable(TABLE_NorthInterface));
    m_pTableSnmp = dynamic_cast<TableSnmp *>(m_db->GetTable(TABLE_NorthSnmp));
    m_pTableModbusTcp = dynamic_cast<TableModbusTcp *>(m_db->GetTable(TABLE_NorthModbusTcp));
    m_pTableModbusRtu = dynamic_cast<TableModbusRtu *>(m_db->GetTable(TABLE_NorthModbusRtu));
}

bool XBatNorth::GetNorthInterface(T_NorthInterface &tNorthInterface) {
    return m_pTableNorthInterface->Get(tNorthInterface);
}

bool XBatNorth::SetNorthInterface(T_NorthInterface tNorthInterface) {
    return m_pTableNorthInterface->Set(tNorthInterface);
}

bool XBatNorth::GetSnmpConfig(T_Snmp &tSnmp) {
    return m_pTableSnmp->Get(tSnmp);
}

bool XBatNorth::SetSnmpConfig(const T_Snmp &tSnmp) {
    return m_pTableSnmp->Set(tSnmp);
}

bool XBatNorth::GetModbusTcpConfig(T_ModbusTcp &tModbusTcp) {
    return m_pTableModbusTcp->Get(tModbusTcp);
}

bool XBatNorth::SetModbusTcpConfig(const T_ModbusTcp &tModbusTcp) {
    return m_pTableModbusTcp->Set(tModbusTcp);
}

bool XBatNorth::GetModbusRtuConfig(T_ModbusRtu &tModbusRtu) {
    return m_pTableModbusRtu->Get(tModbusRtu);
}

bool XBatNorth::SetModbusRtuConfig(const T_ModbusRtu &tModbusRtu) {
    return m_pTableModbusRtu->Set(tModbusRtu);
}
