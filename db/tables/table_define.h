#ifndef XTABLE_DEFINE_H
#define XTABLE_DEFINE_H
#include <mutex>

#include "../../xbat_define.h"
#include "../../common/sqlite_util.h"

using namespace SQLite;

//Table产品类
class TableProduct {
public:
    virtual bool Create() = 0;
    virtual bool Drop() = 0;
};

#endif //XTABLE_DEFINE_H