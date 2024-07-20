#pragma once

#include <cinatra.hpp>
#include <Monitor/MetricManager.h>
#include <mutex>
#include <string>
#include <vector>
#include "XLink.pb.h"

constexpr char* signa         = "3_8_0";
constexpr char* curDischarge  = "3_1_0";
constexpr char* timeDischarge = "3_2_0";
constexpr char* volDischarge  = "3_3_0";
constexpr char* volGroupThr   = "3_5_0";
constexpr char* volBatThr     = "3_6_0";
constexpr char* temBatThr     = "3_7_0";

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