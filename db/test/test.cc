#if 0
#include "typedef.h"
#include "string_util.h"
#include "file_util.h"
#include "time_util.h"
#include "algorithm.h"
#include "json/CJsonObject.h"
#include "sqlite_util.h"
#include "crc.h"
#include "table_alarm.h"
#include "table_group.h"
#include "table_port.h"
#include "table_threshold.h"
#include "../db.h"
using namespace std;

int main(int argc, char** argv) {
    XBatDb *pDb = XBatDb::Inst();
    pDb->InitDb("test.db");
    cout<<"1"<<endl;
    TableGroupParam *tableGroupParam = pDb->GetTableGroupParam();
    /*
    T_GroupParam groupParam;
    groupParam.iGroupIndex = 1;
    groupParam.fIChargeCondition = 5.1;
    groupParam.iRetryCollectCnt = 2;
    groupParam.iRMeasurNextDay = 1234;
    groupParam.iRMeasureDayTime = 2345;
    groupParam.iPeriodOnDischarge = 90;
    groupParam.iPeriodOnCharge = 60;
    groupParam.iRMeasurePeriod = 30;
    tableGroupParam->Set(groupParam);
    cout<<"3"<<endl;

    groupParam.iGroupIndex = 2;
    groupParam.fIChargeCondition = 5.2;
    groupParam.iRetryCollectCnt = 3;
    groupParam.iRMeasurNextDay = 123456;
    groupParam.iRMeasureDayTime = 234567;
    groupParam.iPeriodOnDischarge = 60;
    groupParam.iPeriodOnCharge = 30;
    groupParam.iRMeasurePeriod = 10;
    tableGroupParam->Set(groupParam);
    cout<<"4"<<endl;
    tableGroupParam->SaveCsv("groupParam.csv");
     */
    tableGroupParam->LoadCsv("groupParam.csv");
    return 1;
}
#endif