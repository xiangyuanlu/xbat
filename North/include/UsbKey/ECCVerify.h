#pragma once

#include <cinatra.hpp>
#include <mutex>
#include <string>
#include <vector>
#include "XLink.pb.h"

const std::string signa               = "3_8_0";
const std::string curDischargeGroup1  = "3_1001_0";
const std::string timeDischargeGroup1 = "3_1002_0";
const std::string volDischargeGroup1  = "3_1003_0";
const std::string volGroupThrGroup1   = "3_1005_0";
const std::string volBatThrGroup1     = "3_1006_0";
const std::string temBatThrGroup1     = "3_1007_0";
const std::string capaSwicthGroup1    = "3_1009_0";

const std::string curDischargeGroup2  = "3_2001_0";
const std::string timeDischargeGroup2 = "3_2002_0";
const std::string volDischargeGroup2  = "3_2003_0";
const std::string volGroupThrGroup2   = "3_2005_0";
const std::string volBatThrGroup2     = "3_2006_0";
const std::string temBatThrGroup2     = "3_2007_0";
const std::string capaSwicthGroup2    = "3_2009_0";

namespace Xbat {

class ECCVerify {

private:
    std::mutex mtxVerify;
    std::vector<float> myVec;

public:
    static ECCVerify &GetInstance();
    std::string vecToString(const std::vector<float>&);
    bool isVerifySucc(xbat::BatchUpdateSetpointsRequest& );
};

}