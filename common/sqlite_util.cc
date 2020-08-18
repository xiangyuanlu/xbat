#include "sqlite_util.h"
#include "file_util.h"
Database CreateDb(const string &dbpath) {
    if (CanAccess(dbpath)) {
        Database db(dbpath, OPEN_READWRITE);
        return db;
    }
    Database db(dbpath, OPEN_CREATE | OPEN_READWRITE);
    return db;
}

bool CreateTable(Database &db, const string &tableName, const string &desc) {
    try {
        string dbpath = db.getFilename();
        if (!CanAccess(dbpath)) {
            return false;
        }

        if (db.tableExists(tableName) || desc.size() == 0) {
            return false;
        }
        if (desc.size() == 0) {
            return false;
        }
        string sql = "CREATE TABLE " + tableName + "(" + desc + ")";
        db.exec(sql);
    } catch (exception &e) {
    }
    return true;
}

void DropTable(Database &db, const string &tableName) {
    if (db.tableExists(tableName)) {
        db.exec("drop table " + tableName);
    }
}