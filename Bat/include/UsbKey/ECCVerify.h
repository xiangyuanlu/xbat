#pragma once

#include <cinatra.hpp>
#include <Monitor/MetricManager.h>
#include <mutex>
#include <string>
#include <vector>
#include "XLink.pb.h"

constexpr char* signa    = "3_8_0";
constexpr char* curDischarge  = "3_1001_0";
constexpr char* timeDischarge = "3_1002_0";
constexpr char* volDischarge  = "3_1003_0";
constexpr char* volGroupThr   = "3_1005_0";
constexpr char* volBatThr     = "3_1006_0";
constexpr char* temBatThr     = "3_1007_0";

namespace Xbat {

class ECCVerify {

private:
    mutex mtxVerify;
    std::shared_ptr<MetricQueue> mqu;
    std::vector<float> myVec;

public:
    static ECCVerify &GetInstance();
    std::string vecToString(const std::vector<float>&);
    bool isVerifySucc(xbat::BatchUpdateSetpointsRequest& );

};

}