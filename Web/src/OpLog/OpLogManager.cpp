#include  < OpLog/OpLogManager.h>
OpLogManager::OpLogManager(const string &content) {
    bind(content);
}

OpLogManager::~OpLogManager() {

}

void OpLogManager::bind(const string &content) {
    // CJsonObject reqContentParser(content);

    // string whereContent, sortsContent, pageContent;
    // CJsonObject &termObj = reqContentParser["where"][0]["terms"];
    // int termsCount = termObj.GetArraySize();
    // if (termsCount == 0) {
    //     Errorf("cannot get where array");
    //     m_sWhereDesc = "";
    //     m_sWhereTimeGt = "";
    //     m_sWhereTimeLt = "";
    //     m_sWhereUser = "";
    // }

    // /*--------------------where process-------------------*/
    // /*
    //  * "where": [{
    //     "terms": [{
    //         "field": "desc",
    //         "operator": "like",
    //         "value": "123"
    //     },
    //     {
    //         "field": "time",
    //         "operator": "gt",
    //         "value": "2019-08-07 09:48:30 00:00:00"
    //     },
    //     {
    //         "field": "time",
    //         "operator": "lt",
    //         "value": "2019-08-08 09:48:35 23:59:59"
    //     },
    //     {
    //         "field": "user",
    //         "operator": "like",
    //         "value": "root"
    //     }]
    // }],*/
    // for (int idx = 0; idx < termsCount; idx++) {
    //     string fieldValue = "", operatorValue = "", valueValue = "";

    //     termObj[idx].Get("field", fieldValue);
    //     termObj[idx].Get("operator", operatorValue);
    //     termObj[idx].Get("value", valueValue);

    //     if (fieldValue == "desc") {
    //         m_sWhereDesc = valueValue;
    //     } else if (fieldValue == "time") {
    //         if (operatorValue == "gt") {
    //             m_sWhereTimeGt = valueValue;
    //         } else if (operatorValue == "lt") {
    //             m_sWhereTimeLt = valueValue;
    //         }
    //     } else if (fieldValue == "user") {
    //         m_sWhereUser = valueValue;
    //     } else {
    //         continue;
    //     }
    // }

    // /*--------------------sorts process-------------------*/
    // /*"sorts": [{
    //     "field": "time",
    //     "type": "DESC"
    // }],
    //  */
    // reqContentParser["sorts"][0].Get("field", m_sSortField);
    // reqContentParser["sorts"][0].Get("type", m_sSortsType);
    // Errorf("%s, %s", m_sSortField.c_str(), m_sSortsType.c_str());
    // /*--------------------page process-------------------*/
    // /*"page": {
    //     "number": 1,
    //     "size": 20
    // }*/
    // reqContentParser["page"].Get("number", m_iPageNumer);
    // reqContentParser["page"].Get("size", m_iPageSize);
}

bool OpLogManager::search(json &dataObj) {
    // string temp = m_sWhereDesc;
    // int iResultCount = 0;
    // OpLog::Instance()->GetOpLog(m_opLogResult, m_sWhereUser, m_sWhereTimeGt, m_sWhereTimeLt, temp, m_sSortField, m_sSortsType, m_iPageNumer, m_iPageSize, iResultCount);
    // dataObj.AddEmptySubArray("records");
    // if (m_opLogResult.id.size() == 0) {
    //     CJsonObject pageObject;
    //     pageObject.Set("size", 20);
    //     pageObject.Set("number", m_iPageNumer);
    //     pageObject.Set("total", iResultCount);

    //     dataObj.Set("page", pageObject);
    //     return true;
    // }
    // int count = m_opLogResult.id.size();
    // for (int i = 0; i < count; i++) {
    //     CJsonObject tempObject;
    //     tempObject.Set("id", m_opLogResult.id[i]);
    //     tempObject.Set("user", m_opLogResult.user[i]);
    //     tempObject.Set("module", m_opLogResult.module[i]);
    //     tempObject.Set("type", m_opLogResult.type[i]);
    //     tempObject.Set("ip", m_opLogResult.ip[i]);
    //     tempObject.Set("desc", m_opLogResult.desc[i]);
    //     tempObject.Set("result", m_opLogResult.result[i]);
    //     tempObject.Set("time", m_opLogResult.time[i]);

    //     dataObj["records"].Add(tempObject);
    // }

    // CJsonObject pageObject;
    // pageObject.Set("size", 20);
    // pageObject.Set("number", m_iPageNumer);
    // pageObject.Set("total", iResultCount);

    // dataObj.Set("page", pageObject);

    return true;
}