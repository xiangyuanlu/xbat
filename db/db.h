#ifndef XTABLE_H
#define XTABLE_H

#include "tables/table_define.h"
#include "tables/table_alarm.h"
#include "tables/table_group.h"
#include "tables/table_port.h"
#include "tables/table_system.h"
#include "tables/table_threshold.h"
#include "tables/table_north.h"

//工厂类
class XBatDb {
public:
    static XBatDb *Inst(E_DB_TYPE eDbType) {
        if (m_pInst[eDbType] != nullptr) {
            return m_pInst[eDbType];
        }
        m_pInst[eDbType] = new XBatDb(eDbType);
        return m_pInst[eDbType];
    }
    void InitDb(const string &path);
    void DeleteDb();

    TableProduct* GetTable(E_TABLE_TYPE tableType);
private:
    static XBatDb *m_pInst[DB_MAX_NUM];
    XBatDb(E_DB_TYPE eDbType);
    ~XBatDb();

private:
    E_DB_TYPE m_eDbType;
    string m_sDbPath;
    Database *m_db;
};
#endif //XTABLE_H