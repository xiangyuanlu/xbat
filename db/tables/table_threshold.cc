#include "table_threshold.h"
#include "../../common/csv/include/csvparser.h"

TableThreshold *TableThreshold::m_pInst = nullptr;

TableThreshold::TableThreshold() {
    m_sTableName = "Threshold";
}

TableThreshold::~TableThreshold() {}

bool TableThreshold::Init(Database *db) {
    m_pDb = db;
    return Create();
}

bool TableThreshold::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableThreshold m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iGroupIndex int NOT NULL DEFAULT 1, "
                      "fVGroupMax int NOT NULL DEFAULT 0, "
                      "fVGroupMin int NOT NULL DEFAULT 0, "
                      "fVFcMax int NOT NULL DEFAULT 0, "
                      "fVFcMin int NOT NULL DEFAULT 0, "
                      "fVChargeMax int NOT NULL DEFAULT 0, "
                      "fVDischargeMin int NOT NULL DEFAULT 0, "
                      "fVEquilibriumMax int NOT NULL DEFAULT 0, "
                      "fTMax int NOT NULL DEFAULT 0, "
                      "fTMin int NOT NULL DEFAULT 0, "
                      "fIChargeMax int NOT NULL DEFAULT 0, "
                      "fIDischargeMax int NOT NULL DEFAULT 0, "
                      "fRChangeMax int NOT NULL DEFAULT 0, "
                      "fREquilibriumMax int NOT NULL DEFAULT 0,"
                      "PRIMARY KEY(iGroupIndex)"; //0-Free 1-used
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableThreshold Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThreshold::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableThreshold::Set(T_Threshold data) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iGroupIndex) FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(data.iGroupIndex));
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableThreshold Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThreshold::insert(T_Threshold data) {
    try {
        string sql = "insert into " + m_sTableName + " (iGroupIndex,fVGroupMax,fVGroupMin,fVFcMax,fVFcMin,fVChargeMax,fVDischargeMin,fVEquilibriumMax,fTMax,fTMin,fIChargeMax,fIDischargeMax,fRChangeMax,fREquilibriumMax)values("
                     + to_string(data.iGroupIndex) + ", " + to_string(data.fVGroupMax) + ", " + to_string(data.fVGroupMin) + ", "
                     + to_string(data.fVFcMax) + ", " + to_string(data.fVFcMin) + ", " + to_string(data.fVChargeMax) + ", "
                     + to_string(data.fVDischargeMin)  + ", " + to_string(data.fVEquilibriumMax)  + ", "
                     + to_string(data.fTMax)  + ", " + to_string(data.fTMin)  + ", "
                     + to_string(data.fIChargeMax)  + ", " + to_string(data.fIDischargeMax)  + ", "
                     + to_string(data.fRChangeMax)  + ", " + to_string(data.fREquilibriumMax) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableThreshold insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThreshold::update(T_Threshold data) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                 + "fVGroupMax=" + to_string(data.fVGroupMax) + ", fVGroupMin=" + to_string(data.fVGroupMin)
                 + ", fVFcMax=" + to_string(data.fVFcMax) + ", fVFcMin=" + to_string(data.fVFcMin)
                 + ", fVChargeMax=" + to_string(data.fVChargeMax) + ", fVDischargeMin=" + to_string(data.fVDischargeMin)
                 + ", fVEquilibriumMax=" + to_string(data.fVEquilibriumMax) + ", fTMax=" + to_string(data.fTMax) + ", fTMin=" + to_string(data.fTMin)
                 + ", fIChargeMax=" + to_string(data.fIChargeMax) + ", fIDischargeMax=" + to_string(data.fIDischargeMax) + ", fRChangeMax=" + to_string(data.fRChangeMax)
                 + ", fREquilibriumMax=" + to_string(data.fREquilibriumMax)
                 + " WHERE iGroupIndex=" + to_string(data.iGroupIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableThreshold update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThreshold::GetOne(T_Threshold &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(data.iGroupIndex));
        if (query.executeStep()) {
            data.iGroupIndex = query.getColumn(0);
            data.fVGroupMax = query.getColumn(1).getDouble();
            data.fVGroupMin = query.getColumn(2).getDouble();
            data.fVFcMax = query.getColumn(3).getDouble();
            data.fVFcMin = query.getColumn(4).getDouble();
            data.fVChargeMax = query.getColumn(5).getDouble();
            data.fVDischargeMin = query.getColumn(6).getDouble();
            data.fVEquilibriumMax = query.getColumn(7).getDouble();
            data.fTMax = query.getColumn(8).getDouble();
            data.fTMin = query.getColumn(9).getDouble();
            data.fIChargeMax = query.getColumn(10).getDouble();
            data.fIDischargeMax = query.getColumn(11).getDouble();
            data.fRChangeMax = query.getColumn(12).getDouble();
            data.fREquilibriumMax = query.getColumn(13).getDouble();
        } else {
            return false;
        }
    } catch (exception &e) {
        Errorf("TableThreshold GetOne error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThreshold::GetList(std::vector<T_Threshold> &vctThreshold) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        while (query.executeStep()) {
            T_Threshold data;
            data.iGroupIndex = query.getColumn(0);
            data.fVGroupMax = query.getColumn(1).getDouble();
            data.fVGroupMin = query.getColumn(2).getDouble();
            data.fVFcMax = query.getColumn(3).getDouble();
            data.fVFcMin = query.getColumn(4).getDouble();
            data.fVChargeMax = query.getColumn(5).getDouble();
            data.fVDischargeMin = query.getColumn(6).getDouble();
            data.fVEquilibriumMax = query.getColumn(7).getDouble();
            data.fTMax = query.getColumn(8).getDouble();
            data.fTMin = query.getColumn(9).getDouble();
            data.fIChargeMax = query.getColumn(10).getDouble();
            data.fIDischargeMax = query.getColumn(11).getDouble();
            data.fRChangeMax = query.getColumn(12).getDouble();
            data.fREquilibriumMax = query.getColumn(13).getDouble();

            vctThreshold.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TableThreshold GetList error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThreshold::Delete(int grpIdx) {
    try {
        string sql = "delete from " + m_sTableName + " where iGroupIndex=" + to_string(grpIdx);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableThreshold Delete error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThreshold::LoadCsv(const string &path,std::vector<int> vctGroup) {
    std::vector<string> vctResult;
    CsvParser *csvparser = CsvParser_new(path.c_str(), ",", 1);
    if (csvparser == nullptr) {
        return false;
    }
    const CsvRow *header = CsvParser_getHeader(csvparser);

    if (header == NULL) {
        Errorf("TableThreshold LoadCsv error:%s", CsvParser_getErrorMessage(csvparser));
        CsvParser_destroy(csvparser);
        return false;
    }

    CsvParser_getFields(header);
    CsvRow *row = nullptr;
    bool err = false;
    while ((row = CsvParser_getRow(csvparser)) ) {
        const char **rowFields = CsvParser_getFields(row);
        if (rowFields == nullptr) {
            CsvParser_destroy_row(row);
            CsvParser_destroy(csvparser);
            return true;
        }
        T_Threshold data;//iGroupIndex,fVGroupMax,fVGroupMin,fVFcMax,fVFcMin,fVChargeMax,fVDischargeMin,fVEquilibriumMax,fTMax,fTMin,fIChargeMax,fIDischargeMax,fRChangeMax,fREquilibriumMax
        if (rowFields[0] == nullptr) {
            CsvParser_destroy_row(row);
            CsvParser_destroy(csvparser);
            return false;
        }
        data.iGroupIndex = DecStringToInt(rowFields[0])-1; //导入时组号要减1 导出时组号要加1
        auto checkData = [&](const char *c, float &f) {
            if (c == nullptr) {
                return false;
            }
            string s = c;
            f = ToFloat(s);
            return true;
        };
        if (!checkData(rowFields[1], data.fVGroupMax)) break;
        if (!checkData(rowFields[2], data.fVGroupMin)) break;
        if (!checkData(rowFields[3], data.fVFcMax)) break;
        if (!checkData(rowFields[4], data.fVFcMin)) break;
        if (!checkData(rowFields[5], data.fVChargeMax)) break;
        if (!checkData(rowFields[6], data.fVDischargeMin)) break;
        if (!checkData(rowFields[7], data.fVEquilibriumMax)) break;
        if (!checkData(rowFields[8], data.fTMax)) break;
        if (!checkData(rowFields[9], data.fTMin)) break;
        if (!checkData(rowFields[10], data.fIChargeMax)) break;
        if (!checkData(rowFields[11], data.fIDischargeMax)) break;
        if (!checkData(rowFields[12], data.fRChangeMax)) break;
        if (!checkData(rowFields[13], data.fREquilibriumMax)) break;

        CsvParser_destroy_row(row);
        //TODO 系统刚初始化的时候 数据库是没有记录的 update()是不能导入的  要调用Set()
        for(auto& iGrpIndex : vctGroup){
            if(iGrpIndex == data.iGroupIndex){
                if(Set(data)){//调用的是Set，有则更新，无则放弃，符合加载的最小集合原则: 只要有写入一条成功，就认为数据有效
                    err = true;
                }
            }
        }
    }
    if (row != nullptr) {
        CsvParser_destroy_row(row);
    }
    CsvParser_destroy(csvparser);
    return err;
}

bool TableThreshold::SaveCsv(const string &path) {
    std::vector<T_Threshold> vctThreshold;
    GetList(vctThreshold);
    if (CanAccess(path)) {
        RemoveFile(path);
    }
    //组号  to_string(tThreshold.iGroupIndex+1) 导出时 组号要加1  导入时 组号 减1
    string content = "组号,组电压上限,组电压下限,浮充电压上限,浮充电压下限,充电电压上限,放电电压下限,电压均衡度门限,温度上限,温度下限,充电电流上限,放电电流上限,电阻变化率上限,内阻均衡度上限\n";
    for (T_Threshold &tThreshold : vctThreshold) {
        content += to_string(tThreshold.iGroupIndex+1) + "," + to_string(tThreshold.fVGroupMax) + "," + to_string(tThreshold.fVGroupMin)
                   + "," + to_string(tThreshold.fVFcMax) + "," + to_string(tThreshold.fVFcMin) + "," + to_string(tThreshold.fVChargeMax)
                   + "," + to_string(tThreshold.fVDischargeMin) + "," + to_string(tThreshold.fVEquilibriumMax)
                   + "," + to_string(tThreshold.fTMax) + "," + to_string(tThreshold.fTMin)
                   + "," + to_string(tThreshold.fIChargeMax) + "," + to_string(tThreshold.fIDischargeMax)
                   + "," + to_string(tThreshold.fRChangeMax) + "," + to_string(tThreshold.fREquilibriumMax)
                   + "\n";
    }
    if(!WriteFile(path, content)){
        Errorf("TableThreshold SaveCsv fail");
        return false;
    }

    return true;
}
/*------------------------------------------TableThresholdEnv-------------------------------------------*/
TableThresholdEnv *TableThresholdEnv::m_pInst = nullptr;

TableThresholdEnv::TableThresholdEnv() {
    m_sTableName = "ThresholdEnv";
}

TableThresholdEnv::~TableThresholdEnv() {
}

bool TableThresholdEnv::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TableThresholdEnv::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableThresholdEnv m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "id INTEGER PRIMARY KEY AUTOINCREMENT, "
                      "fTEnvMin int DEFAULT 0, "
                      "fTEnvMax int DEFAULT 60, "
                      "iRelay int NOT NULL DEFAULT 1";
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableThresholdEnv Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThresholdEnv::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableThresholdEnv::insert(T_ThresholdEnv data) {
    try {
        string sTEnvMin,sTEnvMax;
        if (data.bTEnvMin) {
            sTEnvMin = "null";
        } else {
            sTEnvMin = to_string(data.fTEnvMin);
        }

        if (data.bTEnvMax) {
            sTEnvMax = "null";
        } else {
            sTEnvMax = to_string(data.fTEnvMax);
        }
        string sql = "INSERT INTO " + m_sTableName + " (fTEnvMin,fTEnvMax,iRelay) VALUES ("
                     + sTEnvMin + ", " + sTEnvMax + ", " + to_string(data.iRelay) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableThresholdEnv insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThresholdEnv::update(T_ThresholdEnv data) {
    try {
        string sTEnvMin,sTEnvMax;
        if (data.bTEnvMin) {
            sTEnvMin = "null";
        } else {
            sTEnvMin = to_string(data.fTEnvMin);
        }

        if (data.bTEnvMax) {
            sTEnvMax = "null";
        } else {
            sTEnvMax = to_string(data.fTEnvMax);
        }
        string sql = "UPDATE " + m_sTableName + " SET "
                     + "fTEnvMin=" + sTEnvMin + ", fTEnvMax=" + sTEnvMax + ", iRelay=" + to_string(data.iRelay);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableThresholdEnv update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThresholdEnv::Set(T_ThresholdEnv data) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iRelay) FROM " + m_sTableName);
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insert(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableThresholdEnv Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThresholdEnv::Get(T_ThresholdEnv &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        if (query.executeStep()) {
            data.fTEnvMin = query.getColumn(1).getDouble();
            data.bTEnvMin = query.getColumn(1).isNull();
            data.fTEnvMax = query.getColumn(2).getDouble();
            data.bTEnvMax = query.getColumn(2).isNull();
            data.iRelay = query.getColumn(3);
        } else {
            return false;
        }
    } catch (exception &e) {
        Errorf("TableThresholdEnv Get error:%s", e.what());
        return false;
    }
    return true;
}

bool TableThresholdEnv::Delete(int id) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE id=" + to_string(id);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableThresholdEnv Delete error:%s", e.what());
        return false;
    }
    return true;
}