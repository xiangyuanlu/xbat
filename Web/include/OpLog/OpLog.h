#ifndef XWEB_OPLOG_H
#define XWEB_OPLOG_H
#include <string>
#include <vector>
#include <sqlite3.h>

#include <cinatra/nlohmann_json.hpp>

using json = nlohmann::json;
using namespace std;

typedef struct OpLogUnit {
    int id;
    string user;
    string module;
    string type;
    string time;
    string ip;
    string desc;
    string result;
    string args;
} S_OpLog;

typedef struct OpLogResult {
    vector<int> id;
    vector<string> user;
    vector<string> time;
    vector<string> module;
    vector<string> type;
    vector<string> ip;
    vector<string> desc;
    vector<string> result;
    vector<string> args;
} S_OpLogResult;

class OpLog {
public:
    OpLog(const OpLog &) = delete;
    OpLog &operator=(const OpLog &) = delete;

    static OpLog& GetInstance();
    bool Init(const std::string& db_path);

    void WriteOpLog(S_OpLog &op);
    void WriteOpLog(const string &user = "", const string &module = "", const string &type = "", const string &ip = "", const string &desc = "", const string &result = "成功", const string &args = "");

    bool search(json &dataObj);
    bool GetOpLog(S_OpLogResult &result, const string &user, const string &timeGt, const string &timeLt, const string &desc, const string &orderField, const string &orderType, int pageStart, int pageSize, int &resultCount);

private:
    sqlite3* db_;  // Sqlite数据库
    sqlite3_stmt* stmt_update_;
    sqlite3_stmt* stmt_get_list_;
    OpLog();
    ~OpLog();
};

#endif
