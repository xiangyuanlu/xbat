#include <WebAPI.h>
#include <ConfigGlobal.h>
#include <Auth/AuthHandler.h>
#include <BatManager/XbusHandler.h>
#include <BatManager/GroupHandler.h>
#include <AlarmManager/AlarmHandler.h>
#include <ConfigSystem.h>
#include <cinatra/nlohmann_json.hpp>
#include <thread>
#include <spdlog/spdlog.h>
#include <OpLog/OpLog.h>

using namespace nlohmann;
using namespace Xbat::Config;
using namespace cinatra;
namespace Xbat {
namespace Web {

WebAPI::WebAPI() {
    ConfigGlobal &confGbl = ConfigGlobal::GetInstance();
    //init sqlite.db first
    std::string db_dir = confGbl.GetDbsDir();
    if (access(db_dir.c_str(), F_OK) != 0) {
        mkdir(db_dir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }
    std::string db_path = db_dir+"/sqlite.db";
    OpLog::GetInstance().Init(db_path);
    if (access(db_path.c_str(), F_OK) == 0) {
        chmod(db_path.c_str(), 0640);
    }

    server = std::make_shared<http_server>(std::thread::hardware_concurrency()+2);

    server->enable_http_cache(false);  // set global cache
    server->set_res_cache_max_age(86400);
    server->set_cache_max_age(86400);

    server->set_static_dir(confGbl.GetWWWPath());
    server->set_upload_dir(confGbl.GetUploadPath());

    server->set_download_check([](request &req, response &res) -> bool {
        string host = req.get_conn<cinatra::SSL>()->remote_address();
        //检查白名单
        host = host.substr(0, host.find(":"));
        if (ConfigSystem::GetInstance().CheckHostIp(host) != 0) {
            return false;
        }
        //下载文件根据不同url，先生成对应文件
        auto url = string(req.get_url());

        if (url.find("..") != string::npos || url.find("/etc") != string::npos || url.find("passwd") != string::npos) {
        return false;
        }

        if (url.find("alarm_threshold.csv") != string::npos && nullptr != req.get_session().lock()) {
            std::string lg = std::string( req.get_query_value("language"));
            handleExportThreshold(lg);
        }
        if (url.find("sensor_cali.csv") != string::npos && nullptr != req.get_session().lock()) {
            std::string lg = std::string( req.get_query_value("language"));
            handleCaliFile(lg);
        }
        if (url.find("system_backup.tgz") != string::npos && nullptr != req.get_session().lock()) {
            HandleSystemBackup();
        }
        if (url.find("history_alarm.csv") != string::npos && nullptr != req.get_session().lock()) {
            std::string lg = std::string( req.get_query_value("language"));
            HandleExportAlarm(req, res, lg);
        }
        if (url.find("history_data.csv") != string::npos && nullptr != req.get_session().lock()) {
            std::string lg = std::string( req.get_query_value("language"));
            HandleExportHistory(req, res, lg);
        }
        if (url.find("group_param.xlsx") != string::npos && nullptr != req.get_session().lock()) {
            std::string lg = std::string( req.get_query_value("language"));
            handleExportParam(req, res);
        }
        return true;
    });

    server->set_http_handler<GET>("/", [](request &req, response &res) { res.redirect("/index.html"); });

    server->set_validate(1024*1024, [](request &req) -> bool{
        auto url = string(req.get_url());
        if (url.find("..") != string::npos || url.find("passwd") != string::npos|| url.find("shadow") != string::npos) {
            return false;
        }
      return true;
    });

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
