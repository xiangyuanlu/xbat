#ifndef XWEB_OPERATOR_MANAGE
#define XWEB_OPERATOR_MANAGE

#include "OpLog.h"
#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

class OpLogManager {
public:
    OpLogManager(const string &content);
    ~OpLogManager();
    OpLogManager(const OpLogManager &) = delete;
    OpLogManager &operator=(const OpLogManager &) = delete;

    void bind(const string &content);
    bool search(json &dataObj);

private:
    string m_sWhereDesc, m_sWhereTimeGt, m_sWhereTimeLt, m_sWhereUser;
    string m_sSortField, m_sSortsType;
    int m_iPageNumer, m_iPageSize;
    S_OpLogResult m_opLogResult;
};
#endif