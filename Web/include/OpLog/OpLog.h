#ifndef XWEB_OPLOG_H
#define XWEB_OPLOG_H
#include <string>
#include <vector>
// #include <sqlite3.h>
#include <list>

#include <cinatra/nlohmann_json.hpp>

using json = nlohmann::json;

typedef struct OpLogUnit {
    int id;
    std::string user;
    std::string module_name;
    std::string type;
    std::string time;
    std::string ip;
    std::string desc;
    std::string result;
    std::string args;
    std::string language;
} S_OpLog;

typedef struct OpLogResult {
    std::vector<int> id;
    std::vector<std::string> user;
    std::vector<std::string> time;
    std::vector<std::string> module_name;
    std::vector<std::string> type;
    std::vector<std::string> ip;
    std::vector<std::string> desc;
    std::vector<std::string> result;
    std::vector<std::string> args;
} S_OpLogResult;

class OpLog {
public:
    OpLog(const OpLog &) = delete;
    OpLog &operator=(const OpLog &) = delete;

    static OpLog& GetInstance();
    bool Init(const std::string& db_path);

    void WriteOpLog(S_OpLog &op);
    void WriteOpLog(const std::string &user = "", const std::string &module_name = "", const std::string &type = "", const std::string &ip = "", const std::string &desc = "", const std::string &result = "成功", const std::string &args = "", const std::string &lg="zh-CN");

    bool search(json &dataObj);
    bool GetOpLog(S_OpLogResult &result, const std::string &user, const std::string &timeGt, const std::string &timeLt, const std::string &desc, const std::string &orderField, const std::string &orderType, int pageStart, int pageSize, int &resultCount);

    std::list<S_OpLog> GetOpLog(int64_t timeGt, int64_t timeLt, int32_t page, int32_t size, int32_t &ttl);


private:
    // sqlite3* db_;  // Sqlite数据库
    // sqlite3_stmt* stmt_update_;
    // sqlite3_stmt* stmt_get_list_;
    OpLog();
    ~OpLog();
};

#endif
