#ifndef XTABLE_PORT_H
#define XTABLE_PORT_H

#include "table_define.h"
class TablePortRInfo : public TableProduct{
public:
    static TablePortRInfo *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TablePortRInfo();
        return m_pInst;
    }
    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Set(T_RInfo rInfo);
    //用于更改内阻选择状态时，根据端口号获取所有内阻选择信息列表
    bool GetListByPort(int portIndex, std::vector<T_RInfo> &vctRInfo);
    bool GetListByPortAndGroup(int portIndex, int groupIndex, std::vector<T_RInfo> &vctRInfo);
    //自动编址时候更新信息
    bool AddList(int portIndex, int rCnt);
    bool UpdateList(int portIndex, int R_start, int R_size, int groupIndex, int isOccupied);

    //用于重新编址时候，删除端口原有的列表
    bool DeleteByPort(int portIndex);
    //用于组更改内阻选择时，将原来的重置
    bool ResetByPortAndGroup(int portIndex, int groupIndex);
private:
    TablePortRInfo();
    ~TablePortRInfo();
    static TablePortRInfo *m_pInst;

    bool insert(T_RInfo data);
    bool update(T_RInfo data);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};

class TablePortIInfo : public TableProduct{
public:
    static TablePortIInfo *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TablePortIInfo();
        return m_pInst;
    }
    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Set(T_IInfo data);//更改状态时更新信息
    //根据端口号获取列表，用于新增组时候使用
    bool GetListByPort(int portIndex, std::vector<T_IInfo> &vctIInfo);
    bool GetListByPortAndGroup(int portIndex, int groupIndex, std::vector<T_IInfo> &vctIInfo);

    //用于编址完成后写入列表
    bool AddList(int portIndex, int iCnt);
    //用于重新编址时候，删除端口原有的列表
    bool DeleteByPort(int portIndex);
    bool UpdateList(int portIndex, int i_index, int groupIndex = 255, int status = 0);

private:
    TablePortIInfo();
    ~TablePortIInfo();
    static TablePortIInfo *m_pInst;

    bool insert(T_IInfo data);
    bool update(T_IInfo data);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};



class TableRModInfo : public TableProduct{
public:
    static TableRModInfo *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableRModInfo();
        return m_pInst;
    }
    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;

    bool GetRByGroupAndIndex(int groupIndex, int batIndx, float &fR);
    bool SetRByGroupAndIndex(int groupIndex, int batIndx, float fR);
    bool GetDischargeInfo(int groupIndex, int batIndx, float &fAllVolume, int &iAllDischargeTime);
    bool SetDischargeInfo(int groupIndex, int batIndx, float fAllVolume, int iAllDischargeTime);
    bool DelByGroup(int groupIndex);
private:
    TableRModInfo();
    ~TableRModInfo();
    static TableRModInfo *m_pInst;

    bool insert(int iGroupIndex, int iBatIndex, float fR, float fAllVolume, int iAllDischargeTime);
    bool updateR(int groupIndex, int batIndx, float fR);
    bool updateDischargeInfo(int groupIndex, int batIndx, float fAllVolume, int iAllDischargeTime);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};
#endif //XTABLE_PORT_H