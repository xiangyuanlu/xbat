#pragma once

#include <string>

using namespace std;
namespace Xbat {
namespace Util {

class Exec {
public:
    static string Run(const string &commamd);
    static string RunRet(const string &commamd);
};
}
}

