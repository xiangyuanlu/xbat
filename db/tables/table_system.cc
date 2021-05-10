#include "table_system.h"

//------------------------------whitelist-----------------------------------------------
TableWhiteList *TableWhiteList::m_pInst = nullptr;

TableWhiteList::TableWhiteList() {
    m_sTableName = "whiteList";
}

TableWhiteList::~TableWhiteList() {}

bool TableWhiteList::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TableWhiteList::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableWhiteList m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                      "sStart_Ip TEXT NOT NULL DEFAULT '', "
                      "sEnd_Ip TEXT NOT NULL DEFAULT ''";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableWhiteList Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableWhiteList::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableWhiteList::Set(T_WhiteList data) {
    try {
        //std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(id) FROM " + m_sTableName + " WHERE sStart_Ip='" + data.old_start_ip
        + "' AND sEnd_Ip='" + data.old_end_ip + "'");
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableWhiteList Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableWhiteList::insert(T_WhiteList data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (sStart_Ip,sEnd_Ip)values('" + data.start_ip + "', '" + data.end_ip + "')";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableWhiteList Insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableWhiteList::update(T_WhiteList data) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + "sStart_Ip='" + data.start_ip + "', sEnd_Ip='" + data.end_ip
                     + "' WHERE sStart_Ip='" + data.old_start_ip + "' AND sEnd_Ip='" + data.old_end_ip + "'";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableWhiteList update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableWhiteList::GetList(std::vector<T_WhiteList> &vctWhiteList) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        while (query.executeStep()) {
            T_WhiteList data;
            data.start_ip = query.getColumn(1).getString();;
            data.end_ip = query.getColumn(2).getString();

            vctWhiteList.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TableWhiteList GetList error:%s", e.what());
        return false;
    }
    return true;
}

bool TableWhiteList::GetList(std::vector<T_WhiteList> &vctWhiteList, int pageStart, int pageSize, int& iTotal) {
    try {
        Statement getNum(*m_pDb, "SELECT COUNT(id) FROM " + m_sTableName);
        getNum.executeStep();
        iTotal = getNum.getColumn(0);

        int i = 0;
        int iStart = (pageStart - 1) * pageSize;
        int iEnd = pageStart * pageSize;
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " ORDER BY id");
        while (query.executeStep()) {
            i++;
            if (i < iStart) {
                continue;
            }
            if (i > iEnd) {
                break;
            }
            T_WhiteList data;
            data.start_ip = query.getColumn(1).getString();
            data.end_ip = query.getColumn(2).getString();

            vctWhiteList.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TableWhiteList GetList2 error:%s", e.what());
        return false;
    }
    return true;
}

bool TableWhiteList::Delete(T_WhiteList data) {
    try {
        string sql = "delete from " + m_sTableName + " WHERE sStart_Ip='" + data.start_ip + "' and sEnd_Ip='" + data.end_ip + "'";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableWhiteList Delete error:%s", e.what());
        return false;
    }
    return true;
}

bool TableWhiteList::DeleteAll() {
    try {
        string sql = "delete from " + m_sTableName;
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableWhiteList DeleteAll error:%s", e.what());
        return false;
    }
    return true;
}

