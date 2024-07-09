#pragma once

#include <cinatra.hpp>
#include <Monitor/MetricManager.h>
#include <mutex>
#include <string>
#include <variant>

using namespace std;
using namespace cinatra;

namespace Xbat {

class ECCVerify {

private:
    mutex mtxVerify;
    std::shared_ptr<MetricQueue> mqu;
    std::map< std::string, std::string> mymap;

public:
    bool isVerifySucc();
    std::string mapToString(const std::map<std::string, std::string>&);

};

}