#ifndef XTABLE_GROUP_H
#define XTABLE_GROUP_H

#include "table_define.h"

class TableGroupInfo : public TableProduct{
public:
    static TableGroupInfo *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableGroupInfo();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete(int groupIndex);
    bool Set(T_GroupInfo data);
    bool GetList(std::vector<T_GroupInfo> &vctGroupInfo);
    bool GetOne(T_GroupInfo &groupInfo);

private:
    TableGroupInfo();
    ~TableGroupInfo();
    static TableGroupInfo *m_pInst;

    bool insert(T_GroupInfo data);
    bool update(T_GroupInfo data);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};

//包含采集参数
class TableGroupParam : public TableProduct{
public:
    static TableGroupParam *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableGroupParam();
        return m_pInst;
    }
    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    //更改参数前，需要先获取，再更改
    bool Set(T_GroupParam data);
    bool Delete(int groupIdx);
    //获取所有
    bool GetList(std::vector<T_GroupParam> &vctGroupParam);
    //获取单个
    bool GetOne(T_GroupParam &groupParam);

private:
    TableGroupParam();
    ~TableGroupParam();
    static TableGroupParam *m_pInst;

private:
    bool insert(T_GroupParam data);
    bool update(T_GroupParam data);
    bool insertDefault(T_GroupParam data);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};

#endif //XTABLE_GROUP_H