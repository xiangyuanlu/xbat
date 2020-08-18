#include "db.h"
XBatDb *XBatDb::m_pInst[DB_MAX_NUM] = {nullptr};

XBatDb::XBatDb(E_DB_TYPE eDbType) {
    m_eDbType = eDbType;
    m_db = nullptr;
}

void XBatDb::InitDb(const string &path) {
    m_sDbPath = path;
    if (m_db == nullptr) {
        if (CanAccess(path)) {
            m_db = new Database(path, OPEN_READWRITE);
        } else {
            m_db = new Database(path, OPEN_CREATE | OPEN_READWRITE);
        }
    }
}

void XBatDb::DeleteDb() {
    if (m_sDbPath.size() > 0) {
        ExecCmdWithoutResult("rm -rf " + m_sDbPath);
    }
    if (m_db != nullptr) {
        delete m_db; m_db = nullptr;
    }
}

TableProduct* XBatDb::GetTable(E_TABLE_TYPE tableType) {
    if (m_eDbType == DB_CONFIG) {
        switch (tableType) {
            case TABLE_GroupInfo:
                TableGroupInfo::Inst()->Init(m_db);
                return TableGroupInfo::Inst();

            case TABLE_GroupParam:
                TableGroupParam::Inst()->Init(m_db);
                return TableGroupParam::Inst();

            case TABLE_PortRInfo:
                TablePortRInfo::Inst()->Init(m_db);
                return TablePortRInfo::Inst();

            case TABLE_PortIInfo:
                TablePortIInfo::Inst()->Init(m_db);
                return TablePortIInfo::Inst();

            case TABLE_Threshold:
                TableThreshold::Inst()->Init(m_db);
                return TableThreshold::Inst();

            case TABLE_ThresholdEnv:
                TableThresholdEnv::Inst()->Init(m_db);
                return TableThresholdEnv::Inst();

            case TABLE_XbusInfo:
                TableXbusInfo::Inst()->Init(m_db);
                return TableXbusInfo::Inst();

            case TABLE_WhiteList:
                TableWhiteList::Inst()->Init(m_db);
                return TableWhiteList::Inst();

            /*----------------------------North Begin----------------------------*/
            case TABLE_NorthInterface:
                TableNorthInterface::Inst()->Init(m_db);
                return TableNorthInterface::Inst();
            case TABLE_NorthSnmp:
                TableSnmp::Inst()->Init(m_db);
                return TableSnmp::Inst();
            case TABLE_NorthModbusTcp:
                TableModbusTcp::Inst()->Init(m_db);
                return TableModbusTcp::Inst();
            case TABLE_NorthModbusRtu:
                TableModbusRtu::Inst()->Init(m_db);
                return TableModbusRtu::Inst();
            /*----------------------------North End----------------------------*/

            case TABLE_RModInfo:
                TableRModInfo::Inst()->Init(m_db);
                return TableRModInfo::Inst();

            default:
                return nullptr;
        }
    } else if (m_eDbType == DB_DATA){
        switch (tableType) {
            case TABLE_AlarmHistory:
                TableAlarmHistory::Inst()->Init(m_db);
                return TableAlarmHistory::Inst();
            case TABLE_Alarming:
                TableAlarmingInfo::Inst()->Init(m_db);
                return TableAlarmingInfo::Inst();
            default:
                return nullptr;
        }
    }
    return nullptr;
}