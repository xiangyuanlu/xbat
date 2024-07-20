#include <UsbKey/ECCVerify.h>
#include <ctime>
#include <sstream>
#include <iostream>
#include <cinatra/nlohmann_json.hpp>
#include <spdlog/spdlog.h>
#include "Capacity/CapacityCheck.h"

namespace Xbat {

ECCVerify &ECCVerify::GetInstance() {
    static ECCVerify msg;
    return msg;
}

std::string ECCVerify::vecToString(const std::vector<float>& vec)
{
    std::stringstream ss;
    for(auto i = 0; i < vec.size(); ++i)
    {
        ss << vec[i];
        if(i < vec.size() - 1)
        {
            ss << ",";
        }
    }
    SPDLOG_INFO("vecToString={0}", ss.str());

    return ss.str();
}

bool ECCVerify::isVerifySucc(xbat::BatchUpdateSetpointsRequest& pointsReq)
{
    SPDLOG_INFO(" #############  开始 ECC 鉴权 ############# ");
    std::unique_lock<std::mutex> lk(mtxVerify);
    nlohmann::json jsObj;

    auto nameSize = pointsReq.name().size();    //device id
    for (int i = 0; i < pointsReq.setpoints().size(); i++)
    {
        xbat::Setpoint pt = pointsReq.setpoints()[i];
        std::string resId = pt.name();   //resource_id
        auto resIdSize = pt.name().size();
        std::string standard_id = resId.substr(nameSize + 1, resIdSize - 1);
        if(standard_id == signa)
        {
            SPDLOG_INFO(" pbSignature = {} ", pt.value());
            jsObj["pbSignature"] = pt.value();
        }
        if( standard_id == curDischarge || standard_id == timeDischarge || standard_id == volDischarge
            || standard_id == volGroupThr || standard_id == volBatThr || standard_id == temBatThr )
        {
            myVec.emplace_back( std::stof(pt.value()) );
        }
    }
    if(!jsObj.contains("pbSignature"))
    {
        SPDLOG_ERROR(" Error!!! req no find pbSignature ");
        jsObj["pbSignature"] = "";
        // return false;
    }
    std::sort(myVec.begin(), myVec.end());
    SPDLOG_INFO("myVec.size()={0}", myVec.size());
    jsObj["pbData"] = vecToString(myVec);
    SPDLOG_INFO(" ######## post payload, jsObj={0}", jsObj.dump());
    SPDLOG_INFO(" 222222222222222222222 ");

    std::string eccVerifyUrl = "http://127.0.0.1:1300/api/GetECCVerify";    //ECC公钥验签
    auto client = cinatra::client_factory::instance().new_client();
    cinatra::response_data resp = client->post(eccVerifyUrl, jsObj.dump());
    client->close();
    SPDLOG_INFO(" 333333333333333333333 ");
    nlohmann::json jsonResp = nlohmann::json::parse(resp.resp_body);
    SPDLOG_INFO(" ######## jsonResp={0}", jsonResp.dump());
    if(jsonResp.contains("code"))
    {
        nlohmann::json code = jsonResp["code"];
        if(code == 0)
        {
            SPDLOG_INFO(" ECC鉴权成功 ");
            return true;
        }
        else{
            SPDLOG_ERROR(" ECC鉴权失败, code:{} ", code);
            return false;
        }
    }
    return false;
}

}