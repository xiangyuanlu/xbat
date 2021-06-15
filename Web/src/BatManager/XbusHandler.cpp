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
    rJson["data"] = jsData;
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

//自动编址
void handleAutoAddr(request& req, response& res) {
    auto& mng = XbusManager::GetInstance();
    auto xbus = mng.GetXbus(0);
    if (xbus) {
        xbus->AutoAddress();
    }
    //调用GroupManager获取到对应的XBUS，然后调用XBUS的自动编址接口
    //编址中，无法再进行编址  内阻测试中，无法进行编址  波特率设置中，无法进行编址 端口忙，无法进行编址

    //原：编址前删除组  现在：不删除

    //直接编址并先返回已经启动自动编址
}




void InitXbusHandler(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<GET>("/api/v3/bat/port/list", handlePortList);//获取端口列表
    server->set_http_handler<POST>("/api/v3/bat/port/autoaddress", handleAutoAddr);//端口 - 自动编址
}
