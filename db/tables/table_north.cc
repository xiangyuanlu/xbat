#include "table_north.h"


/*------------------------------------------TableSnmp-------------------------------------------*/
TableSnmp *TableSnmp::m_pInst = nullptr;

TableSnmp::TableSnmp() {
    m_sTableName = "northSnmp";
}

TableSnmp::~TableSnmp() {
}

bool TableSnmp::Init(Database *db) {
    m_pDb = db;
    Create();
    T_Snmp data;
    if (Get(data) != true) {
        data.iPort = 161;
        data.iVersion = SNMP_VER_2C;
        data.sCommunityRead = "public";
        data.sCommunityWrite = "private";
        return Set(data);
    }
    return true;
}

bool TableSnmp::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableSnmp m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iVersion INTEGER NOT NULL PRIMARY KEY DEFAULT 1, "
                      "iPort int NOT NULL DEFAULT 161, "
                      "sCommunityRead TEXT NOT NULL DEFAULT 'public', "
                      "sCommunityWrite TEXT NOT NULL DEFAULT 'private' ";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableSnmp error:%s", e.what());
        return false;
    }
    return true;
}

bool TableSnmp::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableSnmp::insert(T_Snmp data) {
    string sql = "INSERT INTO " + m_sTableName + " (iVersion,iPort,sCommunityRead,sCommunityWrite) VALUES ("
                 + to_string(data.iVersion) + ", "  +  to_string(data.iPort) + ", \"" + data.sCommunityRead + "\", \"" + data.sCommunityWrite + "\")";
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableSnmp Insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableSnmp::update(T_Snmp data) {
    string sql = "UPDATE " + m_sTableName + " SET " + "iVersion=" + to_string(data.iVersion) + ", iPort=" + to_string(data.iPort)
                  + ", sCommunityRead=\"" + data.sCommunityRead + "\", sCommunityWrite=\"" + data.sCommunityWrite + "\"";
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableSnmp Update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableSnmp::Set(T_Snmp data) {
    try {
        Statement query(*m_pDb, "SELECT COUNT(iVersion) FROM " + m_sTableName);
        int count;
        query.executeStep();
        count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableSnmp Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableSnmp::Get(T_Snmp &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        if (query.executeStep()) {
            data.iVersion = (E_SNMP_VER)(int)(query.getColumn(0));
            data.iPort = query.getColumn(1);
            data.sCommunityRead = query.getColumn(2).getString();
            data.sCommunityWrite = query.getColumn(3).getString();
        } else {
            data.iVersion = SNMP_VER_NULL;
            return false;
        }
    } catch (exception &e) {
        Errorf("TableSnmp Get error:%s", e.what());
        return false;
    }
    return  true;
}

bool TableSnmp::Delete() {
    T_Snmp data;
    data.iVersion = SNMP_VER_NULL;
    return Set(data);
}


/*------------------------------------------TableModbusTcp-------------------------------------------*/
TableModbusTcp *TableModbusTcp::m_pInst = nullptr;

TableModbusTcp::TableModbusTcp() {
    m_sTableName = "northModbusTcp";
}

TableModbusTcp::~TableModbusTcp() {
}

bool TableModbusTcp::Init(Database *db) {
    m_pDb = db;
    Create();

    T_ModbusTcp data;
    if (Get(data) != true) {
        data.iPort = 502;
        return Set(data);
    }
    return true;
}

bool TableModbusTcp::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableSnmp m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iPort INTEGER NOT NULL PRIMARY KEY DEFAULT 502";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableModbusTcp error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusTcp::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableModbusTcp::insert(T_ModbusTcp data) {
    string sql = "INSERT INTO " + m_sTableName + " (iPort) VALUES ("
                 + to_string(data.iPort) + ")";
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableModbusTcp insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusTcp::update(T_ModbusTcp data) {
    string sql = "UPDATE " + m_sTableName + " SET " + "iPort=" + to_string(data.iPort);
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableModbusTcp update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusTcp::Set(T_ModbusTcp data) {
    try {
        Statement query(*m_pDb, "SELECT COUNT(iPort) FROM " + m_sTableName);
        int count;
        query.executeStep();
        count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableModbusTcp Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusTcp::Get(T_ModbusTcp &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        if (query.executeStep()) {
            data.iPort = query.getColumn(0);
        } else {
            data.iPort = 0;
            return false;
        }
    } catch (exception &e) {
        Errorf("TableModbusTcp Get error:%s", e.what());
        return false;
    }
    return  true;
}

bool TableModbusTcp::Delete() {
    return true;
}

/*------------------------------------------TableModbusRtu-------------------------------------------*/
TableModbusRtu *TableModbusRtu::m_pInst = nullptr;

TableModbusRtu::TableModbusRtu() {
    m_sTableName = "northModbusRtu";
}

TableModbusRtu::~TableModbusRtu() {
}

bool TableModbusRtu::Init(Database *db) {
    m_pDb = db;
    Create();

    T_ModbusRtu data;
    if (Get(data) != true) {
        data.iSlaveAddr = 0;
        data.iBaudRate = 115200;
        data.iStopBit = 1;
        data.iDataBit = 8;
        data.iCheck = 0;
        return Set(data);
    }
    return true;
}

bool TableModbusRtu::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableModbusRtu m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iBaudRate INTEGER NOT NULL PRIMARY KEY DEFAULT 115200,"
                      "iCheck int NOT NULL DEFAULT 0, "
                      "iDataBit int NOT NULL DEFAULT 8, "
                      "iSlaveAddr int NOT NULL DEFAULT 0, "
                      "iStopBit int NOT NULL DEFAULT 1";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableModbusRtu Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusRtu::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableModbusRtu::insert(T_ModbusRtu data) {
    string sql = "INSERT INTO " + m_sTableName + " (iBaudRate,iCheck,iDataBit,iSlaveAddr,iStopBit) VALUES ("
                 + to_string(data.iBaudRate) + ", " + to_string(data.iCheck) + ", " + to_string(data.iDataBit)
                 + ", " + to_string(data.iSlaveAddr) + ", " + to_string(data.iStopBit) + ")";
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableModbusRtu insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusRtu::update(T_ModbusRtu data) {
    string sql = "UPDATE " + m_sTableName + " SET " + "iBaudRate=" + to_string(data.iBaudRate)
              + ", iCheck=" + to_string(data.iCheck) + ", iDataBit=" + to_string(data.iDataBit)
              + ", iSlaveAddr=" + to_string(data.iSlaveAddr) + ", iStopBit=" + to_string(data.iStopBit);
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableModbusRtu update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusRtu::Set(T_ModbusRtu data) {
    try {
        Statement query(*m_pDb, "SELECT COUNT(iBaudRate) FROM " + m_sTableName);
        int count;
        query.executeStep();
        count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableModbusRtu Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableModbusRtu::Get(T_ModbusRtu &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        if (query.executeStep()) {
            data.iBaudRate = query.getColumn(0);
            data.iCheck = query.getColumn(1);
            data.iDataBit = query.getColumn(2);
            data.iSlaveAddr = query.getColumn(3);
            data.iStopBit = query.getColumn(4);
        } else {
            data.iBaudRate = 0;
            return false;
        }
    } catch (exception &e) {
        Errorf("TableModbusRtu Get error:%s", e.what());
        return false;
    }
    return  true;
}

bool TableModbusRtu::Delete() {
    return true;
}


/*------------------------------------------TableNorthInterface-------------------------------------------*/
TableNorthInterface *TableNorthInterface::m_pInst = nullptr;

TableNorthInterface::TableNorthInterface() {
    m_sTableName = "northInterface";
}

TableNorthInterface::~TableNorthInterface() {
}

bool TableNorthInterface::Init(Database *db) {
    m_pDb = db;
    Create();
    T_NorthInterface data;
    if (Get(data) != true) {
        data.iProtocol = NORTH_PROTOCOL_MODBUS_TCP;
        data.iCommunicateType = NORTH_COMMUNICATE_TCP;
        return Set(data);
    }
    return true;
}

bool TableNorthInterface::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableNorthInterface m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iProtocol INTEGER NOT NULL PRIMARY KEY DEFAULT 1,"
                      "iCommunicateType int NOT NULL DEFAULT 0";//0-TCP, 1-RTU
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableNorthInterface Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableNorthInterface::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableNorthInterface::insert(T_NorthInterface data) {
    string sql = "INSERT INTO " + m_sTableName + " (iProtocol,iCommunicateType) VALUES ("
                 + to_string((int)data.iProtocol) + ", " + to_string((int)data.iCommunicateType) + ")";
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableNorthInterface insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableNorthInterface::update(T_NorthInterface data) {
    string sql = "UPDATE " + m_sTableName + " SET " + " iProtocol=" + to_string((int)data.iProtocol)
                 + ", iCommunicateType=" + to_string((int)data.iCommunicateType);
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableNorthInterface update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableNorthInterface::Set(T_NorthInterface data) {
    try {
        Statement query(*m_pDb, "SELECT COUNT(iProtocol) FROM " + m_sTableName);
        int count;
        query.executeStep();
        count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableNorthInterface Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableNorthInterface::Get(T_NorthInterface &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        if (query.executeStep()) {
            data.iProtocol = (E_NORTH_PROTOCOL)(int)(query.getColumn(0));
            data.iCommunicateType = (E_NORTH_COMMUNICATE)(int)(query.getColumn(1));
        } else {
            data.iProtocol = NORTH_PROTOCOL_NONE;
            return false;
        }
    } catch (exception &e) {
        Errorf("TableNorthInterface Get error:%s", e.what());
        return false;
    }
    return  true;
}

bool TableNorthInterface::Delete() {
    return true;
}
