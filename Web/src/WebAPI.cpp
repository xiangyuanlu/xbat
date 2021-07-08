#include <WebAPI.h>
#include <ConfigGlobal.h>
#include <Auth/AuthHandler.h>
#include <BatManager/XbusHandler.h>
#include <BatManager/GroupHandler.h>
#include <System/SystemHandler.h>
#include <AlarmManager/AlarmHandler.h>

#include <cinatra/nlohmann_json.hpp>
#include <thread>

using namespace nlohmann;
using namespace Xbat::Config;
using namespace cinatra;
namespace Xbat {
namespace Web {

WebAPI::WebAPI() {
    server = std::make_shared<http_server>(std::thread::hardware_concurrency());
    ConfigGlobal &confGbl = ConfigGlobal::GetInstance();

    server->enable_http_cache(false);  // set global cache
    server->set_res_cache_max_age(86400);
    server->set_cache_max_age(86400);

    server->set_static_dir(confGbl.GetWWWPath());
    server->set_upload_dir(confGbl.GetUploadPath());

    server->set_download_check([](request &req, response &res) -> bool {
        string host = req.get_conn<cinatra::SSL>()->remote_address();
        //TODO 优先检查白名单
        std::cout<<"host:"<<host<<std::endl;
        if (host.find("192.168.4.117") != string::npos) {
          //  return false;
        }

        //下载文件根据不同url，先生成对应文件
        auto url = string(req.get_url());
        if (url.find("alarm_threshold.csv") != string::npos) {
            handleExportThreshold();
        }
        if (url.find("sensor_cali.csv") != string::npos) {
            handleCaliFile();
        }


        return true;

    });
//    server->set_upload_check([](request &req, response &res) -> bool {
//        auto url = req.get_url();
//
//        if (url == "/api/v1/manage/strip/firmware" ||
//            url == "/api/v1/system/update") { // TODO update url check
//            return true;
//        }
//        return false;
//    });

    server->set_http_handler<GET>("/", [](request &req, response &res) { res.redirect("/index.html"); });

    InitAuth(server);
    InitXbusHandler(server);
    InitGroupManager(server);
    InitSystemHandler(server);
    InitAlarmHandler(server);

    if (server->listen(confGbl.GetWebIP(), confGbl.GetWebPort())) {
        std::thread trdHttp([&] { server->run(); });
        trdHttp.detach();
    }

}

WebAPI::~WebAPI() {}

WebAPI &WebAPI::GetInstance() {
    static WebAPI api;
    return api;
}

}
}
