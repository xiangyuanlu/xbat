//
// Created by wuzhixi on 2019/10/21.
//

#ifndef XBAT_TABLE_SYSTEM_H
#define XBAT_TABLE_SYSTEM_H

#include "table_define.h"

class TableWhiteList : public TableProduct{
public:
    static TableWhiteList *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableWhiteList();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete(T_WhiteList data);
    bool DeleteAll();
    bool Set(T_WhiteList data);

    bool GetList(std::vector<T_WhiteList> &vctWhiteList);
    bool GetList(std::vector<T_WhiteList> &vctWhiteList, int pageStart, int pageSize, int& iTotal);

private:
    TableWhiteList();
    ~TableWhiteList();
    static TableWhiteList *m_pInst;

    bool insert(T_WhiteList data);
    bool update(T_WhiteList data);

private:
    Database *m_pDb;
    string m_sTableName;
};

#endif //XBAT_TABLE_SYSTEM_H
