#include "table_port.h"
TablePortRInfo *TablePortRInfo::m_pInst = nullptr;

TablePortRInfo::TablePortRInfo() {
    m_sTableName = "PortRInfo";
}

TablePortRInfo::~TablePortRInfo() {
}

bool TablePortRInfo::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TablePortRInfo::Create() {
    if (m_pDb == nullptr) {
        Errorf("TablePortRInfo m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iPortIndex INT1 NOT NULL DEFAULT 0, "
                      "iRIndex INT1 NOT NULL DEFAULT 0, "
                      "iGroupIndex INT1 NOT NULL DEFAULT 16, "
                      "bOccupied INT1 NOT NULL DEFAULT 0,"
                      "PRIMARY KEY(iPortIndex, iRIndex)"; //0-Free 1-used
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TablePortRInfo Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortRInfo::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TablePortRInfo::insert(T_RInfo data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iPortIndex,iRIndex,iGroupIndex,bOccupied) VALUES ("
                     + to_string(data.iPortIndex) + ", "
                     + to_string(data.iRIndex) + ", "
                     + to_string(data.iGroupIndex) + ", "
                     + to_string(data.bOccupied) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortRInfo::update(T_RInfo data) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + "iGroupIndex=" + to_string(data.iGroupIndex) + ", bOccupied=" + to_string(data.bOccupied)
                     + " WHERE iPortIndex=" + to_string(data.iPortIndex) + " AND iRIndex=" + to_string(data.iRIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo update error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortRInfo::Set(T_RInfo data) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iPortIndex) FROM " + m_sTableName + " WHERE iPortIndex=" + to_string(data.iPortIndex) + " AND iRIndex=" + to_string(data.iRIndex));
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TablePortRInfo Set error:%s", e.what());
        return false;
    }
    return true;
}

//查询端口全部列表
bool TablePortRInfo::GetListByPort(int portIndex, std::vector<T_RInfo> &vctRInfo) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iPortIndex=" + to_string(portIndex) + " ORDER BY iRIndex ASC");
        while (query.executeStep()) {
            T_RInfo data;
            data.iPortIndex = query.getColumn(0);
            data.iRIndex = query.getColumn(1);
            data.iGroupIndex = query.getColumn(2);
            data.bOccupied = query.getColumn(3).getInt();

            vctRInfo.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TablePortRInfo GetListByPort error:%s", e.what());
        return false;
    }
    if (vctRInfo.size() == 0) {
        return false;
    }
    return true;
}

//获取当前组占用的内阻列表
bool TablePortRInfo::GetListByPortAndGroup(int portIndex, int groupIndex, std::vector <T_RInfo> &vctRInfo) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iPortIndex=" + to_string(portIndex) + " AND iGroupIndex=" + to_string(groupIndex) + " AND bOccupied=1 ORDER BY iRIndex ASC");
        while (query.executeStep()) {
            T_RInfo data;
            data.iPortIndex = query.getColumn(0);
            data.iRIndex = query.getColumn(1);
            data.iGroupIndex = query.getColumn(2);
            data.bOccupied = query.getColumn(3).getInt();

            vctRInfo.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TablePortRInfo GetListByPortAndGroup error:%s", e.what());
        return false;
    }
    if (vctRInfo.size() == 0) {
        return false;
    }
    return true;
}

bool TablePortRInfo::DeleteByPort(int portIndex) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iPortIndex=" + to_string(portIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo DeleteByPort error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortRInfo::AddList(int portIndex, int rCnt) {
    try {
        DeleteByPort(portIndex);
        Transaction transaction(*m_pDb);
        for (int rIdx = 1; rIdx <= rCnt; rIdx++) {
            string sql = "INSERT INTO " + m_sTableName + " (iPortIndex,iRIndex,iGroupIndex,bOccupied) VALUES ("
                         + to_string(portIndex) + ", "
                         + to_string(rIdx) + ", "
                         + to_string(255) + ", "
                         + to_string(0) + ")";
            m_pDb->exec(sql);
        }
        transaction.commit();
    } catch (exception &e) {
        Errorf("TablePortRInfo AddList error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortRInfo::UpdateList(int portIndex, int R_start, int R_size, int groupIndex, int isOccupied) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + "iGroupIndex=" + to_string(groupIndex) + ", bOccupied=" + to_string(isOccupied)
                     + " WHERE iPortIndex=" + to_string(portIndex) + " AND iRIndex>=" + to_string(R_start) + " AND iRIndex<" + to_string(R_start + R_size);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo SetStatus error:%s", e.what());
        return false;
    }

    return true;
}
//用于组删除端口
bool TablePortRInfo::ResetByPortAndGroup(int portIndex, int groupIndex) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + "iGroupIndex=255, bOccupied=0"
                     + " WHERE iPortIndex=" + to_string(portIndex) + " AND iGroupIndex=" + to_string(groupIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo ResetByPortAndGroup error:%s", e.what());
        return false;
    }
    return true;
}

/*----------------------------------------------------------------------------------------------------*/

TablePortIInfo *TablePortIInfo::m_pInst = nullptr;

TablePortIInfo::TablePortIInfo() {
    m_sTableName = "PortIInfo";
}

TablePortIInfo::~TablePortIInfo() {
}

bool TablePortIInfo::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TablePortIInfo::Create() {
    if (m_pDb == nullptr) {
        Errorf("TablePortIInfo m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iPortIndex int NOT NULL DEFAULT 0, "
                      "iIIndex int NOT NULL DEFAULT 0, "
                      "iGroupIndex int NOT NULL DEFAULT 255, "
                      "bOccupied int NOT NULL DEFAULT 0, "
                      "PRIMARY KEY(iPortIndex, iIIndex)"; //0-Free 1-used
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TablePortRInfo Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortIInfo::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TablePortIInfo::insert(T_IInfo data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iPortIndex,iIIndex,iGroupIndex,bOccupied) VALUES ("
                     + to_string(data.iPortIndex) + ", "
                     + to_string(data.iIIndex) + ", "
                     + to_string(data.iGroupIndex) + ", "
                     + to_string(data.bOccupied) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortIInfo::update(T_IInfo data) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + "iGroupIndex=" + to_string(data.iGroupIndex) + ", bOccupied=" + to_string(data.bOccupied)
                     + " WHERE iPortIndex=" + to_string(data.iPortIndex) + " AND iIIndex=" + to_string(data.iIIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo update error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortIInfo::Set(T_IInfo data) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iPortIndex) FROM " + m_sTableName
                             + " WHERE iPortIndex=" + to_string(data.iPortIndex) + " AND iIIndex=" + to_string(data.iIIndex));
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TablePortRInfo Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortIInfo::GetListByPort(int portIndex, std::vector<T_IInfo> &vctIInfo) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iPortIndex=" + to_string(portIndex) + " ORDER BY iIIndex ASC");
        while (query.executeStep()) {
            T_IInfo data;
            data.iPortIndex = query.getColumn(0);
            data.iIIndex = query.getColumn(1);
            data.iGroupIndex = query.getColumn(2);
            data.bOccupied = query.getColumn(3);

            vctIInfo.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TablePortRInfo GetListByPort error:%s", e.what());
        return false;
    }
    if (vctIInfo.size() == 0) {
        return false;
    }
    return true;
}

bool TablePortIInfo::GetListByPortAndGroup(int portIndex, int groupIndex, std::vector <T_IInfo> &vctIInfo) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iPortIndex=" + to_string(portIndex) + " AND iGroupIndex=" + to_string(groupIndex) + " ORDER BY iIIndex ASC");
        while (query.executeStep()) {
            T_IInfo data;
            data.iPortIndex = query.getColumn(0);
            data.iIIndex = query.getColumn(1);
            data.iGroupIndex = query.getColumn(2);
            data.bOccupied = query.getColumn(3);

            vctIInfo.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TablePortRInfo GetListByPortAndGroup error:%s", e.what());
        return false;
    }
    if (vctIInfo.size() == 0) {
        return false;
    }
    return true;
}

bool TablePortIInfo::AddList(int portIndex, int iCnt) {
    try {
        DeleteByPort(portIndex);
        Transaction transaction(*m_pDb);
        for (int iIdx = 1; iIdx <= iCnt; iIdx++) {
            string sql = "INSERT INTO " + m_sTableName + " (iPortIndex,iIIndex,iGroupIndex,bOccupied) VALUES ("
                         + to_string(portIndex) + ", "
                         + to_string(iIdx) + ", "
                         + to_string(255) + ", "
                         + to_string(0) + ")";
            m_pDb->exec(sql);
        }
        transaction.commit();
    } catch (exception &e) {
        Errorf("TablePortRInfo AddList error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortIInfo::DeleteByPort(int portIndex) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iPortIndex=" + to_string(portIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo DeleteByPort error:%s", e.what());
        return false;
    }
    return true;
}

bool TablePortIInfo::UpdateList(int portIndex, int i_index, int groupIndex, int status) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + "iGroupIndex=" + to_string(groupIndex) + ", bOccupied=" + to_string(status)
                     + " WHERE iPortIndex=" + to_string(portIndex) + " AND iIIndex=" + to_string(i_index);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TablePortRInfo UpdateList error:%s", e.what());
        return false;
    }
    return true;
}


/*---------------------------------------------TableRModInfo----------------------------------------------*/

TableRModInfo *TableRModInfo::m_pInst = nullptr;

TableRModInfo::TableRModInfo() {
    m_sTableName = "RModInfo";
}

TableRModInfo::~TableRModInfo() {
}

bool TableRModInfo::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TableRModInfo::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableRModInfo m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }

        string desc = "id INTEGER PRIMARY KEY AUTOINCREMENT, "//序号
                      "iGroupIndex int NOT NULL DEFAULT 255, "
                      "iBatIndex int NOT NULL DEFAULT 0, "
                      "fR float NOT NULL DEFAULT 0,"
                      "fAllVolume float NOT NULL DEFAULT 0,"
                      "iAllDischargeTime int NOT NULL DEFAULT 0";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableRModInfo Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableRModInfo::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableRModInfo::GetRByGroupAndIndex(int groupIndex, int batIndx, float &fR) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(groupIndex) + " AND iBatIndex=" + to_string(batIndx));
        while (query.executeStep()) {
            fR = query.getColumn(3).getDouble();
            break;
        }
    } catch (exception &e) {
        Errorf("TableRModInfo GetRByGroupAndIndex error:%s", e.what());
        return false;
    }

    return true;
}

bool TableRModInfo::SetRByGroupAndIndex(int groupIndex, int batIndx, float fR) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iGroupIndex) FROM " + m_sTableName
                                + " WHERE iGroupIndex=" + to_string(groupIndex) + " AND iBatIndex=" + to_string(batIndx));
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insert(groupIndex, batIndx, fR, 0, 0);
        } else {
            updateR(groupIndex, batIndx, fR);
        }
    } catch (exception &e) {
        Errorf("TablePortRInfo SetRByGroupAndIndex error:%s", e.what());
        return false;
    }
    return true;
}

bool TableRModInfo::GetDischargeInfo(int groupIndex, int batIndx, float &fAllVolume, int &iAllDischargeTime) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(groupIndex) + " AND iBatIndex=" + to_string(batIndx));
        while (query.executeStep()) {
            fAllVolume = query.getColumn(4).getDouble();
            iAllDischargeTime = query.getColumn(5);
            break;
        }
    } catch (exception &e) {
        Errorf("TableRModInfo GetDischargeInfo error:%s", e.what());
        return false;
    }
    return true;
}

bool TableRModInfo::SetDischargeInfo(int groupIndex, int batIndx, float fAllVolume, int iAllDischargeTime) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iGroupIndex) FROM " + m_sTableName
                                + " WHERE iGroupIndex=" + to_string(groupIndex) + " AND iBatIndex=" + to_string(batIndx));
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insert(groupIndex, batIndx, ERROR_DATA_VALUE, fAllVolume, iAllDischargeTime);
        } else {
            updateDischargeInfo(groupIndex, batIndx, fAllVolume, iAllDischargeTime);
        }
    } catch (exception &e) {
        Errorf("TableRModInfo SetDischargeInfo error:%s", e.what());
        return false;
    }
    return true;
}


bool TableRModInfo::insert(int iGroupIndex, int iBatIndex, float fR, float fAllVolume, int iAllDischargeTime) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iGroupIndex,iBatIndex,fR,fAllVolume,iAllDischargeTime) VALUES ("
                     + to_string(iGroupIndex) + ", "
                     + to_string(iBatIndex) + ", "
                     + to_string(fR) + ", "
                     + to_string(fAllVolume) + ", "
                     + to_string(iAllDischargeTime) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableRModInfo insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableRModInfo::updateR(int groupIndex, int batIndx, float fR) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                + " fR=" + to_string(fR) + " WHERE iGroupIndex=" + to_string(groupIndex) + " AND iBatIndex=" + to_string(batIndx);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableRModInfo updateR error:%s", e.what());
        return false;
    }
    return true;
}

bool TableRModInfo::updateDischargeInfo(int groupIndex, int batIndx, float fAllVolume, int iAllDischargeTime) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + " fAllVolume=" + to_string(fAllVolume) + ", iAllDischargeTime=" + to_string(iAllDischargeTime) + " WHERE iGroupIndex=" + to_string(groupIndex) + " AND iBatIndex=" + to_string(batIndx);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableRModInfo updateDischargeInfo error:%s", e.what());
        return false;
    }
    return true;
}

bool TableRModInfo::DelByGroup(int groupIndex) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(groupIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableRModInfo DelByGroup error:%s", e.what());
        return false;
    }
    return true;
}
