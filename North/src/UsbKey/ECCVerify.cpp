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
    SPDLOG_INFO("vecToString = {0}", ss.str());

    return ss.str();
}

void ECCVerify::getGroupNumber(xbat::BatchUpdateSetpointsRequest& pointsReq)
{
    for (int i = 0; i < pointsReq.setpoints().size(); i++)
    {
        xbat::Setpoint point = pointsReq.setpoints()[i];
        std::string resId = point.name();   //resource_id
        std::string standard_id = resId.substr(pointsReq.name().size() + 1, point.name().size() - 1);
        if(standard_id == capaSwicthGroup1)
        {
            SPDLOG_INFO(" Group 1 param ");
            isGroup1 = true;
            break;
        }
        if(standard_id == capaSwicthGroup2)
        {
            SPDLOG_INFO(" Group 2 param ");
            isGroup2 = true;
            break;
        }
    }
    return;
}

bool ECCVerify::isVerifySucc(xbat::BatchUpdateSetpointsRequest& pointsReq)
{
    SPDLOG_INFO(" #############  开始 ECC 鉴权 ############# ");
    std::unique_lock<std::mutex> lk(mtxVerify);
    myVec.clear();
    nlohmann::json jsObj;

    getGroupNumber(pointsReq);

    auto nameSize = pointsReq.name().size();    //device id
    for (int i = 0; i < pointsReq.setpoints().size(); i++)
    {
        xbat::Setpoint point = pointsReq.setpoints()[i];
        std::string resId = point.name();   //resource_id
        auto resIdSize = point.name().size();
        std::string standard_id = resId.substr(nameSize + 1, resIdSize - 1);
        if(standard_id == signa)
        {
            SPDLOG_INFO(" pbSignature = {} ", point.value());
            jsObj["pbSignature"] = point.value();
        }

        if(isGroup1)
        {
            if( standard_id == curDischargeGroup1 || standard_id == timeDischargeGroup1 || standard_id == volDischargeGroup1
                || standard_id == volGroupThrGroup1 || standard_id == volBatThrGroup1 || standard_id == temBatThrGroup1 )
            {
                myVec.emplace_back( std::stof(point.value()) );
            }
        }
        else if(isGroup2)
        {
            if( standard_id == curDischargeGroup2 || standard_id == timeDischargeGroup2 || standard_id == volDischargeGroup2
                || standard_id == volGroupThrGroup2 || standard_id == volBatThrGroup2 || standard_id == temBatThrGroup2 )
            {
                myVec.emplace_back( std::stof(point.value()) );
            }
        }
    }

    if(!jsObj.contains("pbSignature"))
    {
        SPDLOG_ERROR(" Error!!! req no find pbSignature ");
        jsObj["pbSignature"] = "";
    }

    std::sort(myVec.begin(), myVec.end());
    SPDLOG_INFO("myVec.size() = {0}", myVec.size());
    jsObj["pbData"] = vecToString(myVec);
    SPDLOG_INFO(" ###### 222222, post payload, jsObj={0}", jsObj.dump());
    //SPDLOG_INFO(" 222222222222222222222 ");

    std::string eccVerifyUrl = "http://127.0.0.1:2300/api/GetECCVerify";    //ECC公钥验签
    auto client = cinatra::client_factory::instance().new_client();
    cinatra::response_data resp = client->post(eccVerifyUrl, jsObj.dump());
    client->close();
    if(resp.status != 200)
    {
        SPDLOG_INFO(" ----- post status failed, resp.status = {0}", resp.status );
    }

    SPDLOG_INFO(" ----- 333333, resp.resp_body = {0} ", resp.resp_body);
    //SPDLOG_INFO(" 333333333333333333333 ");
    nlohmann::json jsonResp;
    try{
        jsonResp = nlohmann::json::parse(resp.resp_body);
    }
    catch(const std::exception& e) {
        SPDLOG_INFO(" ----- 444444, parse resp error = {0} ", e.what());
    }
    //SPDLOG_INFO(" 66666666666666666666666 ");
    SPDLOG_INFO(" ---666666, jsonResp = {0}", jsonResp.dump());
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