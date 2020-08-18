#ifndef XTABLE_DEFINE_H
#define XTABLE_DEFINE_H
#include <mutex>

#include "../../common/sqlite_util.h"
using namespace SQLite;
using namespace std;
#include "typedef.h"
#include "../../xbat_define.h"
#include "../../common/csv/include/csvparser.h"

//Table产品类
class TableProduct {
public:
    virtual bool Create() = 0;
    virtual bool Drop() = 0;
};

#endif //XTABLE_DEFINE_H