//
// Created by wuzhixi on 2019/10/21.
//

#ifndef XBAT_TABLE_NORTH_H
#define XBAT_TABLE_NORTH_H

#include "table_define.h"

class TableSnmp : public TableProduct{
public:
    static TableSnmp *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableSnmp();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete();
    bool Set(T_Snmp data);
    bool Get(T_Snmp &data);

private:
    TableSnmp();
    ~TableSnmp();
    static TableSnmp *m_pInst;

    bool insert(T_Snmp data);
    bool update(T_Snmp data);

private:
    Database *m_pDb;
    string m_sTableName;
};

class TableModbusTcp : public TableProduct{
public:
    static TableModbusTcp *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableModbusTcp();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete();
    bool Set(T_ModbusTcp data);
    bool Get(T_ModbusTcp &data);

private:
    TableModbusTcp();
    ~TableModbusTcp();
    static TableModbusTcp *m_pInst;

    bool insert(T_ModbusTcp data);
    bool update(T_ModbusTcp data);

private:
    Database *m_pDb;
    string m_sTableName;
};

class TableModbusRtu : public TableProduct{
public:
    static TableModbusRtu *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableModbusRtu();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete();
    bool Set(T_ModbusRtu data);
    bool Get(T_ModbusRtu &data);

private:
    TableModbusRtu();
    ~TableModbusRtu();
    static TableModbusRtu *m_pInst;

    bool insert(T_ModbusRtu data);
    bool update(T_ModbusRtu data);

private:
    Database *m_pDb;
    string m_sTableName;
};

class TableNorthInterface : public TableProduct {
public:
    static TableNorthInterface *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableNorthInterface();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete();
    bool Set(T_NorthInterface data);
    bool Get(T_NorthInterface &data);

private:
    TableNorthInterface();
    ~TableNorthInterface();
    static TableNorthInterface *m_pInst;

    bool insert(T_NorthInterface data);
    bool update(T_NorthInterface data);

private:
    Database *m_pDb;
    string m_sTableName;
};
#endif //XBAT_TABLE_NORTH_H
