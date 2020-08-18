#ifndef XTABLE_ALARM_H
#define XTABLE_ALARM_H

#include "table_define.h"

class TableAlarmHistory : public TableProduct{
public:
    static TableAlarmHistory *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableAlarmHistory();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;
    bool Delete(T_AlarmHistory &alarm);

    bool GetExportList(std::vector<T_AlarmHistory> &vctAlarm, int groupIndex, int startTime, int endTime);
    bool GetListByTimeAndGroup(std::vector<T_AlarmHistory> &vctAlarm, int start_time, int end_time, int groupIndex, S_Page &page);
    bool GetOne(T_AlarmHistory &alarm);

    bool Set(T_AlarmHistory &data);
    bool SetList(std::vector<T_AlarmHistory> &vctAlarmHistory);
    bool SaveHisAlarmCsv(const string &path, int start_time, int end_time, int groupIndex);
private:
    TableAlarmHistory();
    ~TableAlarmHistory();
    static TableAlarmHistory *m_pInst;

private:
    bool insert(T_AlarmHistory data);
    bool update(T_AlarmHistory data);

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};


class TableAlarmingInfo : public TableProduct{
public:
    static TableAlarmingInfo *Inst() {
        if (m_pInst != nullptr) {
            return m_pInst;
        }
        m_pInst = new TableAlarmingInfo();
        return m_pInst;
    }

    bool Init(Database *db);
    bool Create() override;
    bool Drop() override;

    bool Set(T_AlarmHistory &data);
    bool Delete(T_AlarmHistory &alarm);
    bool Delete(int group);
    bool GetAlarmListByGroup(std::vector<T_AlarmHistory> &vctAlarm,int groupIndex);

private:
    TableAlarmingInfo();
    ~TableAlarmingInfo();
    bool insert(T_AlarmHistory data);

    static TableAlarmingInfo *m_pInst;

private:
    mutex m_mutex;
    Database *m_pDb;
    string m_sTableName;
};
#endif //XTABLE_ALARM_H