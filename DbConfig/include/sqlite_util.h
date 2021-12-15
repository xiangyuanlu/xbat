#pragma  once
#include "SQLiteCpp.h"

using namespace SQLite;
using namespace std;
Database CreateDb(const string &dbPath);
bool CreateTable(Database &db, const string &tableName, const string &desc);
void DropTable(Database &db, const string &tableName);

