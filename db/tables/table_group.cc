#include "table_group.h"

/*---------------------------------------------------------TableGroupInfo--------------------------------------------------------------*/
TableGroupInfo *TableGroupInfo::m_pInst = nullptr;

TableGroupInfo::TableGroupInfo() {
    m_sTableName = "GroupInfo";
}

TableGroupInfo::~TableGroupInfo() {
}

bool TableGroupInfo::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TableGroupInfo::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableGroupInfo m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iGroupIndex INTEGER NOT NULL DEFAULT '', "
                      "sBrand TEXT NOT NULL DEFAULT '', "
                      "sModel TEXT NOT NULL DEFAULT '', "
                      "fStdV float NOT NULL DEFAULT 12, "
                      "fFCV float NOT NULL DEFAULT 13.65, "
                      "fStdVolume float NOT NULL DEFAULT 100, "
                      "fISensorRange float NOT NULL DEFAULT 100, "
                      "fRBaseValue float NOT NULL DEFAULT 5, "
                      "fILoad float NOT NULL DEFAULT 0, "
                      "iIPortIndex INTEGER NOT NULL DEFAULT 255, "
                      "iI_Index INTEGER NOT NULL DEFAULT 0, "
                      "iVPortIndex INTEGER NOT NULL DEFAULT 255, "
                      "iV_Index INTEGER NOT NULL DEFAULT 0, "
                      "fVSensorRange float NOT NULL DEFAULT 100, "
                      "PRIMARY KEY(iGroupIndex)"; //0-Free 1-used
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableGroupInfo Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupInfo::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableGroupInfo::insert(T_GroupInfo data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iGroupIndex,sBrand,sModel,fStdV,fFCV,fStdVolume,fISensorRange,fRBaseValue,fILoad,iIPortIndex,iI_Index,iVPortIndex,iV_Index,fVSensorRange) VALUES ("
                     + to_string(data.iGroupIndex) + ", \"" + data.sBrand + "\", \"" + data.sModel + "\", "
                     + to_string(data.fVStd) + ", " + to_string(data.fVStdFc) + ", " + to_string(data.fVolStd)
                     + ", " + to_string(data.fIRange) + ", " + to_string(data.fRBaseValue) + ", " + to_string(data.fIStd)
                     + ", " + to_string(data.iIPortIndex) + ", " + to_string(data.iI_Index)
                     + ", " + to_string(data.iVPortIndex) + ", " + to_string(data.iV_Index)
                     + "," + to_string(data.fVRange)
                     + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableGroupInfo insert error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupInfo::update(T_GroupInfo data) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                     + " sBrand=\"" + data.sBrand + "\",sModel=\"" + data.sModel + "\","
                     + "fStdV=" + to_string(data.fVStd) + ",fFCV=" + to_string(data.fVStdFc)
                     + ",fStdVolume=" + to_string(data.fVolStd) + ",fISensorRange=" + to_string(data.fIRange)
                     + ",fRBaseValue=" + to_string(data.fRBaseValue) + ",fILoad=" + to_string(data.fIStd)
                     + ",iIPortIndex=" + to_string(data.iIPortIndex) + ",iI_Index=" + to_string(data.iI_Index)
                     + ",iVPortIndex=" + to_string(data.iVPortIndex) + ",iV_Index=" + to_string(data.iV_Index)
                     + ",fVSensorRange=" + to_string(data.fVRange)
                     + " WHERE iGroupIndex=" + to_string(data.iGroupIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableGroupInfo update error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupInfo::Set(T_GroupInfo data) {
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
        Errorf("TableGroupInfo Set error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupInfo::GetList(std::vector<T_GroupInfo> &vctGroupInfo) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        while (query.executeStep()) {
            T_GroupInfo data;
            data.iGroupIndex = query.getColumn(0);
            data.sBrand = query.getColumn(1).getString();
            data.sModel = query.getColumn(2).getString();
            data.fVStd = query.getColumn(3).getDouble();
            data.fVStdFc = query.getColumn(4).getDouble();
            data.fVolStd = query.getColumn(5).getDouble();
            data.fIRange = query.getColumn(6).getDouble();
            data.fRBaseValue = query.getColumn(7).getDouble();
            data.fIStd = query.getColumn(8).getDouble();
            data.iIPortIndex = query.getColumn(9).getDouble();
            data.iI_Index = query.getColumn(10).getDouble();
            data.iVPortIndex = query.getColumn(11).getDouble();
            data.iV_Index = query.getColumn(12).getDouble();
            data.fVRange = query.getColumn(13).getDouble();
            vctGroupInfo.push_back(data);
        }
        if (vctGroupInfo.size() == 0) {
            return false;
        }
    } catch (exception &e) {
        Errorf("TableGroupInfo GetList error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupInfo::GetOne(T_GroupInfo &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(data.iGroupIndex));
        if (query.executeStep()) {
            data.iGroupIndex = query.getColumn(0);
            data.sBrand = query.getColumn(1).getString();
            data.sModel = query.getColumn(2).getString();
            data.fVStd = query.getColumn(3).getDouble();
            data.fVStdFc = query.getColumn(4).getDouble();
            data.fVolStd = query.getColumn(5).getDouble();
            data.fIRange = query.getColumn(6).getDouble();
            data.fRBaseValue = query.getColumn(7).getDouble();
            data.fIStd = query.getColumn(8).getDouble();
            data.iIPortIndex = query.getColumn(9).getDouble();
            data.iI_Index = query.getColumn(10).getDouble();
            data.iVPortIndex = query.getColumn(11).getDouble();
            data.iV_Index = query.getColumn(12).getDouble();
            data.fVRange = query.getColumn(13).getDouble();
        } else {
            Errorf("TableGroupInfo GetOne Select none");
            return false;
        }
    } catch (exception &e) {
        Errorf("TableGroupInfo GetOne error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupInfo::Delete(int groupIndex) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(groupIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableGroupInfo Delete error:%s", e.what());
        return false;
    }
    return true;
}

/*---------------------------------------------------------TableGroupParam--------------------------------------------------------------*/
TableGroupParam *TableGroupParam::m_pInst = nullptr;

TableGroupParam::TableGroupParam() {
    m_sTableName = "GroupParam";
}

TableGroupParam::~TableGroupParam() {
}

bool TableGroupParam::Init(Database *db) {
    m_pDb = db;
    Create();
    return true;
}

bool TableGroupParam::Create() {
    if (m_pDb == nullptr) {
        Errorf("TableGroupParam m_pDb is nullptr ERROR");
        return false;
    }
    try {
        if (m_pDb->tableExists(m_sTableName)) {
            return true;
        }
        string desc = "iGroupIndex int NOT NULL DEFAULT 0, "
                      "iRMeasurePeriod int NOT NULL DEFAULT 30, "
                      "iRMeasureDayTime int NOT NULL DEFAULT 82800, "//24小时
                      "iRMeasurPreDay int NOT NULL DEFAULT 0, "
                      "iRMeasurNextDay int NOT NULL DEFAULT 0, "
                      "fIChargeCondition int NOT NULL DEFAULT 5, "
                      "iPeriodOnCharge int NOT NULL DEFAULT 60, "
                      //"iPeriodOnDischarge int NOT NULL DEFAULT 30, "
                      "iRetryCollectCnt int NOT NULL DEFAULT 2, "
                      "PRIMARY KEY(iGroupIndex)"; //0-Free 1-used
        CreateTable(*m_pDb, m_sTableName, desc);
    } catch (exception &e) {
        Errorf("TableGroupParam Create error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupParam::Drop() {
    DropTable(*m_pDb, m_sTableName);
    return true;
}

bool TableGroupParam::insert(T_GroupParam data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iGroupIndex,iRMeasurePeriod,iRMeasureDayTime,iRMeasurPreDay ,iRMeasurNextDay,fIChargeCondition,iPeriodOnCharge,iRetryCollectCnt) VALUES ("
                 + to_string(data.iGroupIndex) + ", " + to_string(data.iRMeasurePeriod)
                 + ", " + to_string(data.iRMeasureDayTime) + ", " + to_string(data.iRMeasurPreDay)+" ," + to_string(data.iRMeasurNextDay)
                 + ", " + to_string(data.fIChargeCondition) + ", " + to_string(data.iPeriodOnCharge)
                 + ", " + to_string(data.iRetryCollectCnt) + ")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableGroupParam insert ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableGroupParam::insertDefault(T_GroupParam data) {
    try {
        string sql = "INSERT INTO " + m_sTableName + " (iGroupIndex, iRMeasurNextDay) VALUES ("+ to_string(data.iGroupIndex) +", "+ to_string(data.iRMeasurNextDay) +")";
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableGroupParam setDefault ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableGroupParam::update(T_GroupParam data) {
    try {
        string sql = "UPDATE " + m_sTableName + " SET "
                 + "iRMeasurePeriod=" + to_string(data.iRMeasurePeriod) + ", iRMeasureDayTime=" + to_string(data.iRMeasureDayTime)+ ", iRMeasurPreDay=" + to_string(data.iRMeasurPreDay)
                 + ", iRMeasurNextDay=" + to_string(data.iRMeasurNextDay) + ", fIChargeCondition=" + to_string(data.fIChargeCondition)
                 + ", iPeriodOnCharge=" + to_string(data.iPeriodOnCharge) + ", iRetryCollectCnt=" + to_string(data.iRetryCollectCnt)
                 + " WHERE iGroupIndex=" + to_string(data.iGroupIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableGroupParam update ERROR, %s", e.what());
        return false;
    }
    return true;
}

bool TableGroupParam::Set(T_GroupParam data) {
    try {
        std::lock_guard<std::mutex> guard(m_mutex);//加锁进行保护，防止多线程干扰
        Statement query(*m_pDb, "SELECT COUNT(iGroupIndex) FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(data.iGroupIndex));
        query.executeStep();
        int count = query.getColumn(0);
        if (count == 0) {
            insertDefault(data);
        } else {
            update(data);
        }
    } catch (exception &e) {
        Errorf("TableGroupParam Set error:%s",e.what());
        return false;
    }
    return true;
}

bool TableGroupParam::GetList(std::vector<T_GroupParam> &vctGroupParam) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName);
        while (query.executeStep()) {
            T_GroupParam data;
            data.iGroupIndex = query.getColumn(0);
            data.iRMeasurePeriod = query.getColumn(1);
            data.iRMeasureDayTime = query.getColumn(2);
            data.iRMeasurPreDay = query.getColumn(3);
            data.iRMeasurNextDay = query.getColumn(4);
            data.fIChargeCondition = query.getColumn(5).getDouble();
            data.iPeriodOnCharge = query.getColumn(6);
            //data.iPeriodOnDischarge = query.getColumn(7);
            data.iRetryCollectCnt = query.getColumn(7);

            vctGroupParam.push_back(data);
        }
    } catch (exception &e) {
        Errorf("TableGroupParam GetList error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupParam::GetOne(T_GroupParam &data) {
    try {
        Statement query(*m_pDb, "SELECT * FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(data.iGroupIndex));
        while (query.executeStep()) {
            data.iGroupIndex = query.getColumn(0);
            data.iRMeasurePeriod = query.getColumn(1);
            data.iRMeasureDayTime = query.getColumn(2);
            data.iRMeasurPreDay = query.getColumn(3);
            data.iRMeasurNextDay = query.getColumn(4);
            data.fIChargeCondition = query.getColumn(5).getDouble();
            data.iPeriodOnCharge = query.getColumn(6);
            data.iRetryCollectCnt = query.getColumn(7);

            break;
        }
    } catch (exception &e) {
        Errorf("TableGroupParam GetOne error:%s", e.what());
        return false;
    }
    return true;
}

bool TableGroupParam::Delete(int iGroupIndex) {
    try {
        string sql = "DELETE FROM " + m_sTableName + " WHERE iGroupIndex=" + to_string(iGroupIndex);
        m_pDb->exec(sql);
    } catch (exception &e) {
        Errorf("TableGroupParam Delete error:%s", e.what());
        return false;
    }
    return true;
}
