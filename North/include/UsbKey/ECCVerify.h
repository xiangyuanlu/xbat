#pragma once

#include <cinatra.hpp>
#include <Monitor/MetricManager.h>
#include <mutex>
#include <string>
#include <vector>
#include "XLink.pb.h"

constexpr char* signa               = "3_8_0";
constexpr char* curDischargeGroup1  = "3_1001_0";
constexpr char* timeDischargeGroup1 = "3_1002_0";
constexpr char* volDischargeGroup1  = "3_1003_0";
constexpr char* volGroupThrGroup1   = "3_1005_0";
constexpr char* volBatThrGroup1     = "3_1006_0";
constexpr char* temBatThrGroup1     = "3_1007_0";
constexpr char* capaSwicthGroup1    = "3_1009_0";


constexpr char* curDischargeGroup2  = "3_2001_0";
constexpr char* timeDischargeGroup2 = "3_2002_0";
constexpr char* volDischargeGroup2  = "3_2003_0";
constexpr char* volGroupThrGroup2   = "3_2005_0";
constexpr char* volBatThrGroup2     = "3_2006_0";
constexpr char* temBatThrGroup2     = "3_2007_0";
constexpr char* capaSwicthGroup2    = "3_2009_0";

namespace Xbat {

class ECCVerify {

private:
    mutex mtxVerify;
    std::vector<float> myVec;
    bool isGroup1 {false};
    bool isGroup2 {true};

public:
    static ECCVerify &GetInstance();
    std::string vecToString(const std::vector<float>&);
    void getGroupNumber(xbat::BatchUpdateSetpointsRequest& );
    bool isVerifySucc(xbat::BatchUpdateSetpointsRequest& );
};

}