#include <iostream>
#include <thread>

#include <OpLog/OpLog.h>
#include <time.h>
#include <iomanip>
#include <sstream>
#include "csv.hpp"
#include <spdlog/spdlog.h>
#include <ConfigSystem.h>
#include <UtilFile.h>
#include <UtilTime.h>
#include <dirent.h>

using namespace std;

bool sortStartTime(const S_OpLog& d1,
                   const S_OpLog& d2) {
  return d1.time > d2.time;
}

OpLog::OpLog(){}

// OpLog::OpLog():stmt_update_(nullptr), stmt_get_list_(nullptr) {}

OpLog::~OpLog() {}

OpLog& OpLog::GetInstance(){
    static OpLog instance;
    return instance;
}

bool OpLog::Init(const string &db_path) {
  //打开数据库
//   int ret = sqlite3_open(db_path.c_str(), &db_);
//   if (ret != SQLITE_OK) {
//     return false;
//   }

//   //创建表SQL语句
//   char *errMsg = 0;
//   const char *sql = "CREATE TABLE IF NOT EXISTS oplog ("
//         "id INTEGER PRIMARY KEY AUTOINCREMENT ,"
//         "user varchar(32) NOT NULL ,"
//         "time varchar(32) NOT NULL ,"
//         "module varchar(64) NOT NULL ,"
//         "type smallint(6) NOT NULL ,"
//         "ip varchar(16) NOT NULL ,"
//         "desc varchar(100) NOT NULL,"
//         "result varchar(6) NOT NULL ,"
//         "args varchar(512)"
//         ")";

//   //创建数据表
//   ret = sqlite3_exec(db_, sql, nullptr, 0, &errMsg);
//   if (ret != SQLITE_OK) {
//     sqlite3_free(errMsg);
//     return false;
//   }
  return true;
}

void OpLog::WriteOpLog(S_OpLog &op) {
//     std::string sql = "INSERT INTO oplog(user, time, module, type, ip, desc, result, args) VALUES(?, ?, ?, ?, ?, ?, ?, ?);";
//     int rc = sqlite3_prepare_v2(db_, sql.c_str(), sql.size(), &stmt_update_, nullptr);
//     if(SQLITE_OK != rc){
//         if (stmt_update_ != nullptr) {
//           sqlite3_finalize(stmt_update_);
//           stmt_update_ = nullptr;
//         }
//         return;
//     }

//     sqlite3_reset(stmt_update_);
//     sqlite3_bind_text(stmt_update_, 1, op.user.c_str(), op.user.length() , nullptr);
//     sqlite3_bind_text(stmt_update_, 2, op.time.c_str(), op.time.length() , nullptr);
//     sqlite3_bind_text(stmt_update_, 3, op.module_name.c_str(), op.module_name.length() , nullptr);
//     sqlite3_bind_text(stmt_update_, 4, op.type.c_str(), op.type.length() , nullptr);
//     sqlite3_bind_text(stmt_update_, 5, op.ip.c_str(), op.ip.length() , nullptr);
//     sqlite3_bind_text(stmt_update_, 6, op.desc.c_str(), op.desc.length() , nullptr);
//     sqlite3_bind_text(stmt_update_, 7, op.result.c_str(), op.result.length() , nullptr);
//     sqlite3_bind_text(stmt_update_, 8, op.args.c_str(), op.args.length() , nullptr);
//     sqlite3_step(stmt_update_);
//     if(nullptr  !=stmt_update_){
//         sqlite3_finalize(stmt_update_);
//         stmt_update_ = nullptr;
//     }
}

    // if (!FileTool::FileExists(rcd_file_.c_str())) {
    //     SPDLOG_ERROR("record file not exist file:{0}",rcd_file_);
    //     return;
    // }

    // std::string r_path = Config::ConfigSystem::GetInstance().GetCapCheckFilePath();
    // XLDocument doc;

    // std::vector<std::string> files;
    // struct dirent *diread;

    // DIR* dir= opendir(r_path.c_str());
    // if(dir != nullptr){
    //     while((diread = readdir(dir)) != nullptr){
    //         string f_n = diread->d_name;
    //         if("xlsx" != f_n.substr(f_n.find_last_of(".")+1)){
    //             continue;
    //         }
    //         files.push_back(diread->d_name);
    //     }
    //     closedir(dir);
    // }


void OpLog::WriteOpLog(const string &user, const string &module_n, const string &type, const string &ip, const string &desc, const string &result, const string &args, const string &lg) {
    std::string rcd_path = Xbat::Config::ConfigSystem::GetInstance().GetOpLogFilePath();
    if (!Xbat::Util::FileTool::PathExists(rcd_path.c_str())) {
        Xbat::Util::FileTool::MakeParentPath(rcd_path.c_str());
    }
    bool has_header = true;

    int64_t tm_s = std::time(NULL);
    std::string tm_file = Xbat::Util::UtilTime::TimestampToString(tm_s, 1);

    std::string rcd_file_ = Xbat::Config::ConfigSystem::GetInstance().GetOpLogFilePath() + tm_file + ".csv";
    if (!Xbat::Util::FileTool::FileExists(rcd_file_.c_str())) {
        has_header = false;
    }
    std::ofstream outfile(rcd_file_.c_str(), ios::out | ios::app);
    if (false == has_header) {
        outfile << "\xEF\xBB\xBF";
    }
    auto writter = csv::make_csv_writer(outfile);

    if (false == has_header) {
        SPDLOG_INFO("creat new oplog file:{0}",rcd_file_);
        writter << std::vector<std::string>({"user", "module", "type", "ip", "desc", "result","args","time","language"});
    }
    string lg_save = lg;
    if("zh-CN" != lg && "en" != lg){
        lg_save = "zh-CN";
    }
    writter << std::make_tuple(user, module_n,type, ip, desc, result,args, Xbat::Util::UtilTime::TimestampToString(tm_s,0), lg_save);
}


std::list<S_OpLog> OpLog::GetOpLog(int64_t timeGt, int64_t timeLt, int32_t page, int32_t size, int32_t &ttl){
    std::list<S_OpLog> rt_list;
    std::string time_begin =  Xbat::Util::UtilTime::TimestampToString(timeGt,0);
    std::string time_end =  Xbat::Util::UtilTime::TimestampToString(timeLt,0);

    int pos = 0;
    pos = time_begin.find_first_of(" ");
    std::string date_begin = time_begin.substr(0,pos);
    pos = time_end.find_last_of(" ");
    std::string date_end = time_end.substr(0, pos);

    std::string r_path = Xbat::Config::ConfigSystem::GetInstance().GetOpLogFilePath();
    int days = Xbat::Config::ConfigSystem::GetInstance().GetOpLogDays();
    int secs = days * 24 *3600;
    std::vector<std::string> files;
    struct dirent *diread;

    DIR* dir= opendir(r_path.c_str());
    int64_t tm_now = std::time(NULL);
    if(dir != nullptr){
        while((diread = readdir(dir)) != nullptr){
            string f_n = diread->d_name;
            string name_only = f_n.substr(0, f_n.find_last_of("."));
            string type_only = f_n.substr(f_n.find_last_of(".") + 1);
            if("csv" == type_only){
                int64_t file_stamp = Xbat::Util::UtilTime::StringToTimestamp(name_only);
                if(0 != file_stamp && tm_now - file_stamp > secs){
                    string f_path =r_path + f_n;
                    Xbat::Util::FileTool::RemoveFile(f_path.c_str());
                    SPDLOG_TRACE("oplog delet file:{0}", f_path);
                }
            }
            if(("csv" != type_only) ||(name_only < date_begin) || (name_only > date_end)){
                continue;
            }
            files.push_back(diread->d_name);
            SPDLOG_TRACE("oplog catch file:{0}", diread->d_name);
        }
        closedir(dir);
    }

    int idx = 0;
    int count_pass = 0;
    int start = (page - 1) * size;
    int end = page * size;
    int total = 0;
    for(auto& f : files){
        string f_path =r_path + f;
        csv::CSVReader reader(f_path);
        // SPDLOG_DEBUG(" +++ bytes order module:{0}", reader.utf8_bom());
        for(auto& row : reader) {
            S_OpLog olog;
            olog.time = row["time"].get<std::string>();

            if(olog.time < time_begin || olog.time > time_end){
                continue;
            }
            total += 1;
            count_pass += 1;
            // if (count_pass < start || count_pass >= end) {
            //     continue;
            // }

            if (count_pass < start+1 || count_pass > end) {
                continue;
            }
            olog.id = idx + 1;
            idx ++;
            olog.language = row["language"].get<std::string>();
            if("zh-CN" != olog.language && "en" != olog.language){
                olog.language = "zh-CN";
            }
            olog.user = row["user"].get<std::string>();
            olog.module_name = row["module"].get<std::string>();
            olog.type = row["type"].get<std::string>();
            olog.ip = row["ip"].get<std::string>();
            olog.desc = row["desc"].get<std::string>();
            olog.result = row["result"].get<std::string>();
            olog.args = row["args"].get<std::string>();
            // SPDLOG_DEBUG(" ------------ log get time:{0} module:{1} type:{2}", olog.time, olog.module_name, olog.type);
            rt_list.push_back(olog);
        }
    }
    ttl = total;

    rt_list.sort(sortStartTime);
    return rt_list;
}


bool OpLog::GetOpLog(S_OpLogResult &result, const string &user, const string &timeGt, const string &timeLt, const string &desc, const string &orderField, const string &orderType, int pageStart, int pageSize, int &resultCount) {
    // if (pageSize <= 0) {
    //     pageStart = 1;
    // }
    // string user2, timeGt2, timeLt2, desc2, orderField2, orderType2;
    // if (user.size() == 0) {
    //     user2 = "%%";
    // } else {
    //     user2 = "%" + user + "%";
    // }
    // if (timeGt.size() == 0) {
    //     timeGt2 = "0000-00-00 00:00:00";
    // } else {
    //     timeGt2 = timeGt;
    // }

    // if (timeLt.size() == 0) {
    //     timeLt2 = "9999-12-31 23:59:59";
    // } else {
    //     timeLt2 = timeLt;
    // }

    // if (desc.size() == 0) {
    //     desc2 = "%%";
    // } else {
    //     desc2 = "%" + desc + "%";
    // }

    // if (orderField.size() == 0) {
    //     orderField2 = "time";
    // } else {
    //     orderField2 = orderField;
    // }

    // if (orderType.size() == 0) {
    //     orderType2 = "DESC";
    // } else {
    //     orderType2 = orderType;
    // }

    // string sql = "SELECT id, user, time, module, type, ip, desc, result, args FROM oplog WHERE user LIKE \'" + user2 + "\' AND time > \'" + timeGt2
    //     + "\' AND time < \'" + timeLt2 + "\' AND desc LIKE \'" + desc2 + "\' ORDER BY " + orderField2 + " " + orderType2 + ";";

    // int rc = sqlite3_prepare_v2(db_, sql.c_str(), sql.size(), &stmt_get_list_, nullptr);
    // if (rc != SQLITE_OK) {
    //   if (stmt_get_list_ != nullptr) {
    //     sqlite3_finalize(stmt_get_list_);
    //     stmt_get_list_ = nullptr;
    //   }
    //   return false;
    // }

    // while (sqlite3_step(stmt_get_list_) == SQLITE_ROW) {
    //     result.id.push_back(sqlite3_column_int(stmt_get_list_, 0));
    //     result.user.push_back((const char*)sqlite3_column_text(stmt_get_list_, 1));
    //     result.time.push_back((const char*)sqlite3_column_text(stmt_get_list_, 2));
    //     result.module_name.push_back((const char*)sqlite3_column_text(stmt_get_list_, 3));
    //     result.type.push_back((const char*)sqlite3_column_text(stmt_get_list_, 4));
    //     result.ip.push_back((const char*)sqlite3_column_text(stmt_get_list_, 5));
    //     result.desc.push_back((const char*)sqlite3_column_text(stmt_get_list_, 6));
    //     result.result.push_back((const char*)sqlite3_column_text(stmt_get_list_, 7));
    //     result.args.push_back((const char*)sqlite3_column_text(stmt_get_list_, 8));
    // }

    // resultCount = result.id.size();
    // if (resultCount == 0) {
    //     return false;
    // }
    // int size = resultCount;
    // if (size > pageSize) {
    //     size = pageSize;
    // }
    // sqlite3_reset(stmt_get_list_);

    // string start = to_string((pageStart - 1) * pageSize);
    // string size2 = to_string(size);
    // string sql2 = "SELECT id, user, time, module, type, ip, desc, result, args FROM oplog WHERE user LIKE \'" + user2 +"\' AND time > \'" + timeGt2
    //                          + "\' AND time < \'" + timeLt2 + "\' AND desc LIKE \'" + desc2 + "\' ORDER BY " + orderField2 + " " + orderType2 + " LIMIT " + start + ", " + size2 + ";";
    // rc = sqlite3_prepare_v2(db_, sql2.c_str(), sql2.size(), &stmt_get_list_, nullptr);
    // if (rc != SQLITE_OK) {
    //   if (stmt_get_list_ != nullptr) {
    //     sqlite3_finalize(stmt_get_list_);
    //     stmt_get_list_ = nullptr;
    //   }
    //   return false;
    // }

    // while (sqlite3_step(stmt_get_list_) == SQLITE_ROW) {
    //     result.id.push_back(sqlite3_column_int(stmt_get_list_, 0));
    //     result.user.push_back((const char*)sqlite3_column_text(stmt_get_list_, 1));
    //     result.time.push_back((const char*)sqlite3_column_text(stmt_get_list_, 2));
    //     result.module_name.push_back((const char*)sqlite3_column_text(stmt_get_list_, 3));
    //     result.type.push_back((const char*)sqlite3_column_text(stmt_get_list_, 4));
    //     result.ip.push_back((const char*)sqlite3_column_text(stmt_get_list_, 5));
    //     result.desc.push_back((const char*)sqlite3_column_text(stmt_get_list_, 6));
    //     result.result.push_back((const char*)sqlite3_column_text(stmt_get_list_, 7));
    //     result.args.push_back((const char*)sqlite3_column_text(stmt_get_list_, 8));
    // }

    // if(nullptr  !=stmt_get_list_){
    //     sqlite3_finalize(stmt_get_list_);
    //     stmt_get_list_ = nullptr;
    // }
    return true;
}


// bool OpLog::GetOpLog(S_OpLogResult &result, const string &user, const string &timeGt, const string &timeLt, const string &desc, const string &orderField, const string &orderType, int pageStart, int pageSize, int &resultCount) {
//     if (pageSize <= 0) {
//         pageStart = 1;
//     }

//     try {
//         Session tmp(Poco::Data::SQLite::Connector::KEY, m_dbFile);
//         if (tmp.getConnectionTimeout() != Session::LOGIN_TIMEOUT_DEFAULT) {
//             return false;
//         }
//         tmp.setConnectionTimeout(5);
//         if (!tmp.isConnected()) {
//             return false;
//         }

//         string user2, timeGt2, timeLt2, desc2, orderField2, orderType2;
//         if (user.size() == 0) {
//             user2 = "%%";
//         } else {
//             user2 = "%" + user + "%";
//         }
//         if (timeGt.size() == 0) {
//             timeGt2 = "0000-00-00 00:00:00";
//         } else {
//             timeGt2 = timeGt;
//         }

//         if (timeLt.size() == 0) {
//             timeLt2 = "9999-12-31 23:59:59";
//         } else {
//             timeLt2 = timeLt;
//         }

//         if (desc.size() == 0) {
//             desc2 = "%%";
//         } else {
//             desc2 = "%" + desc + "%";
//         }

//         if (orderField.size() == 0) {
//             orderField2 = "time";
//         } else {
//             orderField2 = orderField;
//         }

//         if (orderType.size() == 0) {
//             orderType2 = "DESC";
//         } else {
//             orderType2 = orderType;
//         }
//         Errorf("%s, %s", orderField2.c_str(), orderType2.c_str());
//         string sessionStr = "SELECT id, user, time, module, type, ip, desc, result, args FROM oplog WHERE user LIKE \'" + user2 + "\' AND time > \'" + timeGt2
//                             + "\' AND time < \'" + timeLt2 + "\' AND desc LIKE \'" + desc2 + "\' ORDER BY " + orderField2 + " " + orderType2 + ";";
//         Errorf("%s", sessionStr.c_str());
//         tmp << sessionStr,
//                 into(result.id), into(result.user), into(result.time), into(result.module), into(result.type), into(result.ip), into(result.desc), into(result.result), into(result.args), now;
//         resultCount = result.id.size();
//         if (resultCount == 0) {
//             Errorf("cannot found");
//             return false;
//         }
//         int size = resultCount;
//         if (size > pageSize) {
//             size = pageSize;
//         }
//         string start = to_string((pageStart - 1) * pageSize);
//         string size2 = to_string(size);
//         string sessionStr2 = "SELECT id, user, time, module, type, ip, desc, result, args FROM oplog WHERE user LIKE \'" + user2 +"\' AND time > \'" + timeGt2
//                              + "\' AND time < \'" + timeLt2 + "\' AND desc LIKE \'" + desc2 + "\' ORDER BY " + orderField2 + " " + orderType2 + " LIMIT " + start + ", " + size2 + ";";
//         Errorf("%s", sessionStr2.c_str());
//         tmp << sessionStr2,
//                 into(result.id), into(result.user), into(result.time), into(result.module), into(result.type), into(result.ip), into(result.desc), into(result.result), into(result.args), now;
//     } catch (const std::exception &e) {
//         Errorf("GetOpLog exception:%s", e.what());
//         return false;
//     }
//     return true;
// }

#if 0
int main(){
    S_OpLog op;

    op.user = "admin";
    op.module = "配置";
    op.type = "更新";
    op.time = "2019-08-07";
    op.ip = "127.0.0.1";
    op.desc = "示例";
    op.result = "成功";
    op.args = "";

    OpLog::Instance()->Init("oplog.db");

    OpLog::Instance()->WriteOpLog(op);

    S_OpResult opResult;
    OpLog::Instance()->GetOpLog(opResult, "admin", "2018-00-00 00:00:00", "2020-00-00 00:00:00", "%示%");

    return 0;
}
#endif