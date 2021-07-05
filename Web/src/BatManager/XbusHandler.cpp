#include <BatManager/XbusHandler.h>
#include <Transfer/XbusManager.h>
#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace Xbat;
using namespace Xbat::Transfer;

//获取端口列表，包含模块数量、编址状态
void handlePortList(request& req, response& res) {
    json jsData;
    auto& mng = XbusManager::GetInstance();
    for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
        auto xbus = mng.GetXbus(i);
        if (xbus) {
            auto js = xbus->GetInfo();
            jsData.push_back(js);
        }
    }

    json rJson;
    json listJson;
    listJson["list"] = jsData;
    rJson["data"] = listJson;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

//自动编址
void handleAutoAddr(request& req, response& res) {
    int32_t port = req.get_query_value<int32_t>("port");

    auto& mng = XbusManager::GetInstance();
    auto xbus = mng.GetXbus(port);
    if (!xbus) {
        json rJson;
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Port invalid";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }
    int rc = xbus->ExcAutoAddress();
    if (rc == 0) {
        json rJson;
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    string msg = "Failed";
    if (rc == 1) msg = "Xbus is autoAddressing.";
    if (rc == 2) msg = "Xbus is busy.";
    json rJson;
    rJson["error_code"] = to_string(rc);
    rJson["error_msg"] = msg;
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    return;
    //编址中，无法再进行编址  内阻测试中，无法进行编址  波特率设置中，无法进行编址 端口忙，无法进行编址
    //直接编址并先返回已经启动自动编址
}

//根据端口获取电流编号
void handleIorVCountByPort(request& req, response& res) {
    string url = string(req.get_url());
    int32_t port = req.get_query_value<int32_t>("port");
    int32_t groupId = 0;
    if (url.find("i_count") != string::npos) {
        groupId = req.get_query_value<int32_t>("group");

    }

    int startAddr = 0x8000;
    if (url.find("v_count") != string::npos) {
        startAddr = 0x9000;
    }
    json jsList;
    auto& mng = XbusManager::GetInstance();
    auto xbus = mng.GetXbus(port);
    if (xbus) {
        //每个端口下一般最多只有10个电流模块，当前预留循环15个
        for (int iAddr = 1 + startAddr; iAddr < 15 + startAddr; iAddr++) {
            auto sensor = xbus->GetSensor(iAddr);
            if (sensor) {
                if (url.find("v_count") != string::npos) {
                    json js;
                    js["port"] = port;
                    js["i_index"] = iAddr - startAddr;
                    jsList.push_back(js);
                } else {
                    int gId = sensor->GetGroup();
                    if (gId < 0 || gId == groupId) {
                        json js;
                        js["port"] = port;
                        js["i_index"] = iAddr - startAddr;
                        js["status"] = gId == groupId ? 1 : 0;
                        jsList.push_back(js);
                    }
                }

            }
        }
    }

    json rJson;
    json jsData;
    jsData["list"] = jsList;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleBatRIndexList(request& req, response& res) {
    json jsList;
    int32_t port = req.get_query_value<int32_t>("port");
    auto& mng = XbusManager::GetInstance();
    auto xbus = mng.GetXbus(port);
    if (xbus) {
        for (int iAddr = 1; iAddr < 255; iAddr++) {
            auto sensor = xbus->GetSensor(iAddr);
            if (sensor) {
                int gId = sensor->GetGroup();
                json js;
                js["r_index"] = iAddr;
                js["status"] = gId >= 0 ? 1 : 0;
                jsList.push_back(js);
            }
        }
    }

    json rJson;
    json jsData;
    jsData["list"] = jsList;
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}



void handleXbusConfig(request& req, response& res) {
    json rJson;
    auto& mng = XbusManager::GetInstance();
    bool bRet = true;
    if (req.get_method() == "GET") {
        json jsData;
        string status = "";
        for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
            auto xbus = mng.GetXbus(i);
            if (xbus) {
                jsData["version"] = to_string(xbus->GetProtocol());
                jsData["xbus" + to_string(i+1)] = xbus->GetBandrate();
                if (xbus->GetStatus() != 0) {
                    if (status != "") status += ",";
                    status += to_string(i+1);
                }
            }
        }
        jsData["status"] = status;
    } else {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        try {
            int32_t version = js["version"].get<int32_t>();
            for (int i = 0; i < XBAT_MAX_XBUS_NUM; i++) {
                auto xbus = mng.GetXbus(i);
                if (xbus) {
                    xbus->SetConfig(version, js["xbus" + to_string(i+1)].get<int32_t>());
                }
            }
        } catch (const std::exception& e) {
            json rJson;
            rJson["error_code"] = "99";
            rJson["error_msg"] = "Set Failed";
            res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
            return;
        }
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void InitXbusHandler(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<GET>("/api/v3/bat/port/list", handlePortList);//获取端口列表
    server->set_http_handler<POST>("/api/v3/bat/port/autoaddress", handleAutoAddr);//端口 - 自动编址
    server->set_http_handler<GET>("/api/v3/bat/group/r_num_list", handleBatRIndexList);//查询内阻模块编号列表
    server->set_http_handler<GET>("/api/v3/bat/port/i_count", handleIorVCountByPort);//根据端口获取电流编号
    server->set_http_handler<GET>("/api/v3/bat/port/v_count", handleIorVCountByPort);//根据端口获取电压编号
    server->set_http_handler<GET, POST>("/api/v3/system/xbus", handleXbusConfig);//xbus南向配置
}
