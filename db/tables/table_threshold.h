#ifndef XTABLE_THRESHOLD_H
#define XTABLE_THRESHOLD_H

#include "table_define.h"
class TableThreshold : public TableProduct{
public:
    static TableThreshold *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableThreshold();
        return m_pInst;
    }
    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete(int grpIdx);
    bool Set(T_Threshold data);
    bool GetOne(T_Threshold &data);
    bool GetList(std::vector<T_Threshold> &vctAlarm);
    bool LoadCsv(const string &path, std::vector<int> vctGroup);
    bool SaveCsv(const string &path);

private:
    TableThreshold();
    ~TableThreshold();
    static TableThreshold *m_pInst;

    bool insert(T_Threshold data);
    bool update(T_Threshold data);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};

class TableThresholdEnv : public TableProduct {
public:
    static TableThresholdEnv *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableThresholdEnv();
        return m_pInst;
    }
    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete(int id);
    bool Set(T_ThresholdEnv data);
    bool Get(T_ThresholdEnv &data);

private:
    TableThresholdEnv();
    ~TableThresholdEnv();
    static TableThresholdEnv *m_pInst;

    bool insert(T_ThresholdEnv data);
    bool update(T_ThresholdEnv data);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};
#endif //XTABLE_THRESHOLD_H