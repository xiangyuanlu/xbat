#include <UsbKey/ECCVerify.h>
#include <ctime>
#include <sstream>
#include <iostream>
#include <cinatra/nlohmann_json.hpp>
#include <spdlog/spdlog.h>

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

bool ECCVerify::isVerifySucc(xbat::BatchUpdateSetpointsRequest& pointsReq)
{
    SPDLOG_INFO(" #############  开始 ECC 鉴权 ############# ");

    SPDLOG_INFO(" not use USBKey, return true directly ");
    return true;

    // std::lock_guard<std::mutex> lk(mtxVerify);
    // myVec.clear();
    // nlohmann::json jsObj;

    // for (int i = 0; i < pointsReq.setpoints().size(); i++)
    // {
    //     xbat::Setpoint point = pointsReq.setpoints()[i];
    //     std::string resId = point.name();   //resource_id
    //     if(resId == signa)
    //     {
    //         SPDLOG_INFO(" pbSignature = {0} ", point.value());
    //         jsObj["pbSignature"] = point.value();
    //     }
    //     //SPDLOG_INFO(" !!!!!!!!!!!!!!!!!!!!!!!! ");
    //     if( resId == curDischargeGroup1 || resId == timeDischargeGroup1 || resId == volDischargeGroup1
    //         || resId == volGroupThrGroup1 || resId == volBatThrGroup1 || resId == temBatThrGroup1
    //         || resId == curDischargeGroup2 || resId == timeDischargeGroup2 || resId == volDischargeGroup2
    //         || resId == volGroupThrGroup2 || resId == volBatThrGroup2 || resId == temBatThrGroup2 )
    //     {
    //         myVec.emplace_back( std::stof(point.value()) );
    //     }
    //     //SPDLOG_INFO(" 22222222222 ");
    // }

    // SPDLOG_INFO(" ************* ");
    // if(!jsObj.contains("pbSignature"))
    // {
    //     SPDLOG_ERROR(" Error!!! req no find pbSignature ");
    //     jsObj["pbSignature"] = "";
    // }

    // std::sort(myVec.begin(), myVec.end());
    // SPDLOG_INFO("myVec.size() = {0}", myVec.size());
    // jsObj["pbData"] = vecToString(myVec);
    // SPDLOG_INFO(" ###### 222222, post payload, jsObj={0}", jsObj.dump());

    // std::string eccVerifyUrl = "http://127.0.0.1:2300/api/GetECCVerify";    //ECC公钥验签
    // auto client = cinatra::client_factory::instance().new_client();
    // cinatra::response_data resp = client->post(eccVerifyUrl, jsObj.dump());
    // client->close();
    // if(resp.status != 200)
    // {
    //     SPDLOG_ERROR(" ------ post status failed, resp.status = {0}", resp.status );
    // }
    // SPDLOG_INFO(" ------ 333333, resp.resp_body = {0} ", resp.resp_body);
    // nlohmann::json jsonResp;
    // try{
    //     jsonResp = nlohmann::json::parse(resp.resp_body);
    // }
    // catch(const std::exception& e) {
    //     SPDLOG_INFO(" ------ 444444, resp.resp_body parse error = {0} ", e.what());
    // }
    // SPDLOG_INFO(" ------ 555555, parsed jsonResp = {0}", jsonResp.dump());
    // if(jsonResp.contains("code"))
    // {
    //     nlohmann::json code = jsonResp["code"];
    //     if(code == 0)
    //     {
    //         SPDLOG_INFO("  ECC鉴权成功  ");
    //         return true;
    //     }
    //     else{
    //         SPDLOG_ERROR("  ECC鉴权失败, code={0} ", code);
    //         return false;
    //     }
    // }
    // return false;

}

}