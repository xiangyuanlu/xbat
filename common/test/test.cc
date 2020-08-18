#if 0

#include <map>
#include "typedef.h"
#include "string_util.h"
#include "file_util.h"
#include "time_util.h"
#include "algorithm.h"
#include "json/CJsonObject.h"
#include "sqlite_util.h"
#include "crc.h"
using namespace std;

int main() {
    map<int, int> mapT;
    mapT[1] = 1;
    mapT[2] = 2;
    mapT[3] = 3;
    mapT[4] = 4;
    for (auto &iter : mapT) {
        cout<<iter.first<<", "<< iter.second<<endl;
    }
    return 1;
}
#endif