#include <UsbKey/ECCVerify.h>
#include <ctime>
#include <strstream>
#include <iostream>
#include <vector>
#include <stdexcept>
#include <cinatra/nlohmann_json.hpp>
#include <spdlog/spdlog.h>
// #include <variant>

using namespace nlohmann;

namespace Xbat {

std::string ECCVerify::mapToString(const std::map< std::string, std::string >& mp)
{
    std::stringstream ss;
    bool first = true;
    for(auto& pair : mp)
    {
        if(!first)
        {
            ss << ",";
        }
        ss << pair.first << ":" << pair.second;
        first = false;
    }
    return ss.str();
}

bool ECCVerify::isVerifySucc() {
    std::unique_lock<std::mutex> lk(mtxVerify);

    nlohmann::json jsObj = nlohmann::json::object();

    mqu = MetricManager::GetInstance().AddMetricQueue();
    auto teles = mqu->GetTelemetry();
    auto metrics = mqu->GetMetrics();
    for (auto i = 0; i < metrics.size(); i++) {
        if(metrics[i]->ID() == "0_17_3_8_0")    //sign校验值
        {
            jsObj["pbSignature"] = metrics[i]->ValueTxt();
            break;
        }
    }
    for (auto te : teles) {
        if(te->PID() == "0_18" || te->PID() == "0_19")  //核容
        {
            for(auto me : metrics)
            {
                if(me->ID() == te->ID())
                {
                    mymap.insert( make_pair(me->ID(), me->ValueTxt()) );
                }
            }
        }
    }

    jsObj["pbData"] = mapToString(mymap);
    spdlog::info("post payload, jsObj={}", jsObj.dump());

    std::string eccVerifyUrl = "http://127.0.0.1:1300/api/GetECCVerify";    //ECC公钥验签
    auto client = cinatra::client_factory::instance().new_client();
    response_data resp = client->post(eccVerifyUrl, jsObj.dump());
    nlohmann::json jsonResp = nlohmann::json::parse(resp.resp_body);
    if(jsonResp.contains("code"))
    {
        nlohmann::json code = jsonResp["code"];
        if(code == 0)
        {
            spdlog::info(" ECC鉴权成功 ");
            return true;  //成功/失败,要上报结果,不区分topic
        }
        else{
            spdlog::info(" ECC鉴权失败 ");
            return false;
        }
    }
    // client->close();

    return false;
}

}