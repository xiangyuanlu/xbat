#include "table_alarm.h"
#include "../../common/error_util.h"

TableAlarmHistory *TableAlarmHistory::m_pInst = nullptr;

TableAlarmHistory::TableAlarmHistory() {
    m_sTableName = "AlarmHistory";
}

TableAlarmHistory::~TableAlarmHistory() {

}

bool TableAlarmHistory::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TableAlarmHistory::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableAlarmHistory m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                      "iPortIndex INT1 NOT NULL DEFAULT 0, "
                      "iGroupIndex INT1 NOT NULL DEFAULT 0, "
                      "iSensorType INT1 NOT NULL DEFAULT 0, "
                      "iSensorIndex INT2 NOT NULL DEFAULT 0, "
                      "iAlarmType INT1 NOT NULL DEFAULT 0, "
                      "fAlarmValue float NOT NULL DEFAULT 0, "
                      "iAlarmTime int DEFAULT 0, "
                      "iRestoreTime int DEFAULT 0";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableAlarmHistory Create ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmHistory::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableAlarmHistory::insert(T_AlarmHistory data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iPortIndex,iGroupIndex,iSensorType,iSensorIndex,iAlarmType, fAlarmValue, iAlarmTime,iRestoreTime) VALUES ("
                + to_string(data.iPortIndex) + ", " + to_string(data.iGroupIndex) + ", "
                + to_string(data.iSensorType) + ", " + to_string(data.iSensorIndex) + ", "
                + to_string(data.iAlarmType) + ", " + to_string(data.fAlarmValue) + ", " + to_string(data.iAlarmTime) + ", "
                + to_string(data.iRestoreTime) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableAlarmHistory Insert ERROR, %s", e.what());
        return false;
    }
    return true;
}

//只需要更新恢复时间
bool TableAlarmHistory::update(T_AlarmHistory data) {
    string sql = "UPDATE " + m_sTableName + " SET "
                 + "iRestoreTime=" + to_string(data.iRestoreTime)
                 + " WHERE iGroupIndex=" + to_string(data.iGroupIndex) + " AND iPortIndex=" + to_string(data.iPortIndex)
                 + " AND iSensorType=" + to_string(data.iSensorType) + " AND iSensorIndex=" + to_string(data.iSensorIndex)
                 + " AND iAlarmType=" + to_string(data.iAlarmType);
    try {
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableAlarmHistory Update ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmHistory::Set(T_AlarmHistory &data) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iGroupIndex) FROM " + m_sTableName
                                + " WHERE iGroupIndex=" + to_string(data.iGroupIndex) + " AND iPortIndex=" + to_string(data.iPortIndex)
                                + " AND iSensorType=" + to_string(data.iSensorType) + " AND iSensorIndex=" + to_string(data.iSensorIndex)
                                + " AND iAlarmType=" + to_string(data.iAlarmType) + " AND iAlarmTime=" + to_string(data.iAlarmTime));
        int count;
        query.executeStep();
        count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableAlarmHistory Set ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmHistory::GetOne(T_AlarmHistory &alarm) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName
                                + " ORDER BY id WHERE iGroupIndex=" + to_string(alarm.iGroupIndex) + " AND iPortIndex=" + to_string(alarm.iPortIndex)
                                + " AND iSensorType=" + to_string(alarm.iSensorType) + " AND iSensorIndex=" + to_string(alarm.iSensorIndex));

        while (query.executeStep()) {
            alarm.iPortIndex = query.getColumn(1);
            alarm.iGroupIndex = query.getColumn(2);
            alarm.iSensorType = query.getColumn(3);
            alarm.iSensorIndex = query.getColumn(4);
            alarm.iAlarmType = query.getColumn(5);
            alarm.fAlarmValue = query.getColumn(6).getDouble();
            alarm.iAlarmTime = query.getColumn(7);
            alarm.iRestoreTime = query.getColumn(8);
        }
    } catch (exception &e) {
        Errorf("TableAlarmHistory GetOne ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmHistory::GetExportList(std::vector<T_AlarmHistory> &vctAlarm, int groupIndex, int startTime, int endTime) {
    try {
        string querySql, whereSql;
        bool hasWhere = false;
        if (groupIndex >= XBUS_MAX_GROUP_NUM) {
            querySql = "SELECT * FROM " + m_sTableName;
            hasWhere = false;
        } else {
            querySql = "SELECT * FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(groupIndex);
            hasWhere = true;
        }
        //起始时间和结束时间 都大于0 表示都传了时间 否则不按时间查询
        if (startTime > 0 && endTime > 0) {
            if (hasWhere) {
                whereSql = " AND  iAlarmTime>" + to_string(startTime) + " AND iAlarmTime<" + to_string(endTime)+ " ORDER BY id asc " ;
            } else {
                whereSql = " WHERE  iAlarmTime>" + to_string(startTime) + " AND iAlarmTime<" + to_string(endTime)+ " ORDER BY id asc ";
            }
        }

        querySql = querySql + whereSql ;
        Statement query(*m_pDb, querySql);

        while (query.executeStep()) {
            T_AlarmHistory data;
            data.iPortIndex = query.getColumn(1);
            data.iGroupIndex = query.getColumn(2);
            data.iSensorType = query.getColumn(3);
            data.iSensorIndex = query.getColumn(4);
            data.iAlarmType = query.getColumn(5);
            data.fAlarmValue = query.getColumn(6).getDouble();
            data.iAlarmTime = query.getColumn(7);
            data.iRestoreTime = query.getColumn(8);

            vctAlarm.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TableAlarmHistory GetList ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmHistory::GetListByTimeAndGroup(std::vector<T_AlarmHistory> &vctAlarm, int start_time, int end_time,int groupIndex, S_Page &page) {
    try {
        bool isWhere = false;
        string querySql, countSql;
        querySql = "SELECT * FROM " + m_sTableName;
        countSql ="SELECT count(*) FROM " + m_sTableName;
        if (groupIndex < XBUS_MAX_GROUP_NUM) {
            querySql += " WHERE iGroupIndex=" + to_string(groupIndex);
            countSql += " WHERE iGroupIndex=" + to_string(groupIndex);
            isWhere = true;
        }

        if (start_time > 0) {
            querySql += isWhere ? " AND ":" WHERE ";
            countSql += isWhere ? " AND ":" WHERE ";
            querySql += "iAlarmTime>" + to_string(start_time);
            countSql += "iAlarmTime>" + to_string(start_time);
            isWhere = true;
        }

        if (end_time > 0) {
            querySql += isWhere ? " AND ":" WHERE ";
            countSql += isWhere ? " AND ":" WHERE ";
            querySql += "iAlarmTime<" + to_string(end_time);
            countSql += "iAlarmTime<" + to_string(end_time);
        }
        querySql += " ORDER BY id desc ";
        countSql += " ORDER BY id desc ";


        //1--查询总记录数
        Statement queryCnt(*m_pDb, countSql);
        int count = 0;
        queryCnt.executeStep();
        count = queryCnt.getColumn(0);
        page.total = count;

        //2--分页查询
        int offset = (page.number - 1) * page.size;
        if (offset < 0) {
            offset = 0;
        }

        string limitSql = " LIMIT " + to_string(offset) + " ," + to_string(page.size);
        querySql = querySql + limitSql;

        Statement query(*m_pDb, querySql);
        while (query.executeStep()) {
            T_AlarmHistory data;
            data.iPortIndex = query.getColumn(1);
            data.iGroupIndex = query.getColumn(2);
            data.iSensorType = query.getColumn(3);
            data.iSensorIndex = query.getColumn(4);
            data.iAlarmType = query.getColumn(5);
            data.fAlarmValue = query.getColumn(6).getDouble();
            data.iAlarmTime = query.getColumn(7);
            data.iRestoreTime = query.getColumn(8);

            vctAlarm.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TableAlarmHistory GetListByTime ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmHistory::Delete(T_AlarmHistory &alarm) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(alarm.iGroupIndex) + " AND iPortIndex=" + to_string(alarm.iPortIndex)
                     + " AND iSensorType=" + to_string(alarm.iSensorType) + " AND iSensorIndex=" + to_string(alarm.iSensorIndex) + " AND iAlarmType=" + to_string(alarm.iAlarmType)
                     + " AND iAlarmTime=" + to_string(alarm.iAlarmTime);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableAlarmHistory Delete ERROR, %s", e.what());
        return false;
    }
    return true;
}

//导出历史告警数据
bool TableAlarmHistory::SaveHisAlarmCsv(const string &path, int start_time, int end_time, int groupIndex){
    std::vector<T_AlarmHistory> vctHisAlarm;
    GetExportList(vctHisAlarm, groupIndex, start_time, end_time);
    if (CanAccess(path)) {
        RemoveFile(path);
    }
    int iIndex=0;
    string content = "序号,电池组号,模块地址编号,告警内容,告警时间,恢复时间,当前状态\n";
    for (T_AlarmHistory &alarm : vctHisAlarm) {
        iIndex++;
        string addr = "";
        if (alarm.iAlarmType < ALARM_T_ENV_TOO_LARGE) {
            if (alarm.iSensorIndex != 0) {
                switch (alarm.iSensorType) {
                    case SENSOR_R:
                        addr = "内阻";
                        break;
                    case SENSOR_I:
                        addr = "电流";
                        break;
                    case SENSOR_V:
                        addr = "电压";
                        break;
                    default:
                        break;
                }
                addr += to_string(alarm.iSensorIndex);
            }
        } else {
            switch (alarm.iAlarmType) {
                case ALARM_T_ENV_TOO_SMALL:
                case ALARM_T_ENV_TOO_LARGE:
                    addr = "环境温度-" + to_string(alarm.iSensorIndex);
                    break;
                case ALARM_BAT_COMMUNICATION_EXCEPTION:
                    addr = "内阻" + to_string(alarm.iSensorIndex);
                    break;
                case ALARM_PORT_COMMUNICATION_EXCEPTION:
                    addr = "XBUS" + to_string(alarm.iPortIndex + 1);
                    alarm.fAlarmValue = -9999; //标记为无value
                    break;
                case ALARM_BAT_MEASURE_FAIL:
                    addr = "电压" + to_string(alarm.iSensorType);
                    break;
                default:
                    continue;
            }
        }

        string alarm_content = GetAlarmString((E_ALARM_TYPE) alarm.iAlarmType);
        vector <string> vStr;
        vStr = SplitString(alarm_content, "|");

        char buf[20];
        memset(buf, 0, sizeof(char) * 20);
        //0x40 温度告警 精度0.1
        if (alarm.iAlarmType >= ALARM_T_START && alarm.iAlarmType < ALARM_T_MAX) {
            sprintf(buf, "%.1f", alarm.fAlarmValue);
        } else if (alarm.iAlarmType >= ALARM_V_START && alarm.iAlarmType < ALARM_V_MAX) {
            sprintf(buf, "%.3f", alarm.fAlarmValue);//电压告警，精度0.001
        } else {
            if (alarm.fAlarmValue > -1000) { //存在value，附加上
                sprintf(buf, "%.2f", alarm.fAlarmValue);
            }
        }

        if (vStr.size() >= 1) {
            alarm_content = vStr[0] + " 触发值:" + buf;
            if (vStr.size() >= 2) {
                alarm_content += vStr[1];
            }
        } else {
            alarm_content = alarm_content + " 触发值:" + buf;
        }

        string sAlarmTime = TimestampToString((time_t)alarm.iAlarmTime,0);

        string sStatus = "";
        string sRestoreTime = "";
        if(alarm.iRestoreTime > 0){
            sRestoreTime=TimestampToString((time_t)alarm.iRestoreTime,0);
            sStatus = "恢复正常";
        }else {
            sRestoreTime = "";
            sStatus = "告警";
        }
        string sGroup = "";
        if (alarm.iGroupIndex < XBUS_MAX_GROUP_NUM) {
            sGroup = to_string(alarm.iGroupIndex+1);
        }
        content += to_string(iIndex) + "," + sGroup + "," + addr
                   + "," + alarm_content + "," + sAlarmTime + "," + sRestoreTime + "," + sStatus
                   + "\n";

    }
    WriteFile(path, content);

    return true;
}

bool TableAlarmHistory::SetList(std::vector<T_AlarmHistory> &vctAlarmHistory) {
    try {
        for (T_AlarmHistory &alarmHistory : vctAlarmHistory) {
           Set(alarmHistory);
        }
    } catch (exception &e) {
        Errorf("TableAlarmHistory SetList ERROR, %s", e.what());
        return false;
    }
    return true;
}



TableAlarmingInfo *TableAlarmingInfo::m_pInst = nullptr;

TableAlarmingInfo::TableAlarmingInfo() {
    m_sTableName = "AlarmingInfo";
}

TableAlarmingInfo::~TableAlarmingInfo() {

}

bool TableAlarmingInfo::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TableAlarmingInfo::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableAlarmingInfo m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                      "iPortIndex INT1 NOT NULL DEFAULT 0, "
                      "iGroupIndex INT1 NOT NULL DEFAULT 0, "
                      "iSensorType INT1 NOT NULL DEFAULT 0, "
                      "iSensorIndex INT2 NOT NULL DEFAULT 0, "
                      "iAlarmType INT1 NOT NULL DEFAULT 0, "
                      "fAlarmValue float NOT NULL DEFAULT 0, "
                      "iAlarmTime int DEFAULT 0, "
                      "iRestoreTime int DEFAULT 0";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableAlarmingInfo Create ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmingInfo::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableAlarmingInfo::insert(T_AlarmHistory data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iPortIndex,iGroupIndex,iSensorType,iSensorIndex,iAlarmType, fAlarmValue, iAlarmTime,iRestoreTime) VALUES ("
                     + to_string(data.iPortIndex) + ", " + to_string(data.iGroupIndex) + ", "
                     + to_string(data.iSensorType) + ", " + to_string(data.iSensorIndex) + ", "
                     + to_string(data.iAlarmType) + ", " + to_string(data.fAlarmValue) + ", " + to_string(data.iAlarmTime) + ", "
                     + to_string(data.iRestoreTime) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableAlarmHistory Insert ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmingInfo::Set(T_AlarmHistory &data) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iGroupIndex) FROM " + m_sTableName
                                + " WHERE iGroupIndex=" + to_string(data.iGroupIndex) + " AND iPortIndex=" + to_string(data.iPortIndex)
                                + " AND iSensorType=" + to_string(data.iSensorType) + " AND iSensorIndex=" + to_string(data.iSensorIndex)
                                + " AND iAlarmType=" + to_string(data.iAlarmType) + " AND iAlarmTime=" + to_string(data.iAlarmTime));
        int count;
        query.executeStep();
        count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        }
    } catch (exception &e) {
        Errorf("TableAlarmHistory Set ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmingInfo::GetAlarmListByGroup(std::vector<T_AlarmHistory> &vctAlarm,int groupIndex) {
    try {
        bool isWhere = false;
        string querySql, countSql;
        querySql = "SELECT * FROM " + m_sTableName +  " WHERE iGroupIndex=" + to_string(groupIndex) + " AND iRestoreTime=0";

        Statement query(*m_pDb, querySql);
        while (query.executeStep()) {
            T_AlarmHistory data;
            data.iPortIndex = query.getColumn(1);
            data.iGroupIndex = query.getColumn(2);
            data.iSensorType = query.getColumn(3);
            data.iSensorIndex = query.getColumn(4);
            data.iAlarmType = query.getColumn(5);
            data.fAlarmValue = query.getColumn(6).getDouble();
            data.iAlarmTime = query.getColumn(7);
            data.iRestoreTime = query.getColumn(8);

            vctAlarm.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TableAlarmHistory GetAlarmListByGroup ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmingInfo::Delete(T_AlarmHistory &alarm) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(alarm.iGroupIndex) + " AND iPortIndex=" + to_string(alarm.iPortIndex)
                     + " AND iSensorType=" + to_string(alarm.iSensorType) + " AND iSensorIndex=" + to_string(alarm.iSensorIndex) + " AND iAlarmType=" + to_string(alarm.iAlarmType)
                     + " AND iAlarmTime=" + to_string(alarm.iAlarmTime);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableAlarmHistory Delete ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableAlarmingInfo::Delete(int group) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(group);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableAlarmingInfo Delete ERROR, %s", e.what());
        return false;
    }
    return true;
}

