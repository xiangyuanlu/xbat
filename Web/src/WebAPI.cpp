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
#include <cmrc/cmrc.hpp>
#include "Capacity/RecordManager.h"

CMRC_DECLARE(ssl);

using namespace nlohmann;
using namespace Xbat::Config;
using namespace cinatra;
namespace Xbat {
namespace Web {

static bool download_check(request &req, response &res){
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

    if (url.find("alarm_threshold.csv") != string::npos) {
        std::string lg = std::string( req.get_query_value("language"));
        handleExportThreshold(req, res, lg);
    }
    if (url.find("sensor_cali.csv") != string::npos) {
        std::string lg = std::string( req.get_query_value("language"));
        handleCaliFile(req, res, lg);
    }
    if (url.find("system_backup.tgz") != string::npos) {
        HandleSystemBackup(req, res);
    }
    if (url.find("history_alarm.csv") != string::npos) {
        std::string lg = std::string( req.get_query_value("language"));
        HandleExportAlarm(req, res, lg);
    }
    if (url.find("history_data.csv") != string::npos) {
        std::string lg = std::string( req.get_query_value("language"));
        HandleExportHistory(req, res, lg);
    }
    if (url.find("group_param.xlsx") != string::npos) {
        std::string lg = std::string( req.get_query_value("language"));
        handleExportParam(req, res);
    }
    return true;
}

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

    std::string up_dir = confGbl.GetUploadPath();
    if (access(up_dir.c_str(), F_OK) != 0) {
        mkdir(up_dir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }else{
        chmod(up_dir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }
    //init ssl
    if(1 == confGbl.GetSafeMod()){
        server_ssl = std::make_shared<http_ssl_server>(std::thread::hardware_concurrency() + 10);   //+2 -> +10
        auto fs = cmrc::ssl::get_filesystem();
        auto cfgSsl = fs.open("ssl/server.crt");
        std::string crt_str = cfgSsl.cbegin();
        cfgSsl = fs.open("ssl/server.key");
        std::string key_str = cfgSsl.cbegin();
        SPDLOG_TRACE("server cert len1:{0} len2:{1}", crt_str.size(), key_str.size());

        server_ssl->set_ssl_conf_with_str(crt_str, key_str);

        server_ssl->enable_http_cache(true);  // set global cache
        server_ssl->set_res_cache_max_age(86400);
        server_ssl->set_cache_max_age(86400);

        server_ssl->set_static_dir(confGbl.GetWWWPath());
        server_ssl->set_upload_dir(up_dir);
        server_ssl->set_download_check(download_check);

        server_ssl->set_http_handler<GET>( "/", [](request &req, response &res) { res.redirect("/index.html"); });
        server_ssl->set_http_handler<GET>("/and/", [](request &req, response &res) { res.redirect("/and/index.html"); });

        InitAuthSsl(server_ssl);
        InitXbusHandlerSsl(server_ssl);
        InitGroupManagerSsl(server_ssl);
        InitSystemHandlerSsl(server_ssl);
        InitAlarmHandlerSsl(server_ssl);
        SPDLOG_TRACE("before server listen ip:{0} port:{1}", confGbl.GetWebIP(), confGbl.GetWebPortEnhance());
        if (server_ssl->listen(confGbl.GetWebIP(), confGbl.GetWebPortEnhance())) {
            std::thread trdHttp([&] { server_ssl->run(); });
            trdHttp.detach();
        }
    }else{
        server = std::make_shared<http_server>(std::thread::hardware_concurrency()+10);

        server->enable_http_cache(false);  // set global cache
        server->set_res_cache_max_age(86400);
        server->set_cache_max_age(86400);

        server->set_static_dir(confGbl.GetWWWPath());
        server->set_upload_dir(up_dir);
        server->set_download_check(download_check);
        server->set_http_handler<GET>("/", [](request &req, response &res) { res.redirect("/index.html"); });
        server->set_http_handler<GET>("/and/", [](request &req, response &res) { res.redirect("/and/index.html"); });
        server->set_http_handler<GET>("/download/cap_check_record.xlsx", [](request &req, response &res) {
        int64_t tm = req.get_query_value<int64_t>("time_start");
        // std::string rcd_file = Capacity::RecordManager::GetInstance().GetRecordFile(tm);
        std::string rcd_file = Capacity::RecordManager::GetInstance().GetRecordFileV1(tm);

        if (access(rcd_file.c_str(), F_OK) != 0) {
            return;
        }

        string fileDir = ConfigSystem::GetInstance().CurrentDir() + "www/download/";
        if (access(fileDir.c_str(), F_OK) != 0) {
            mkdir(fileDir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
        }
        std::string dst_file = fileDir + "ccr.xlsx";
        if (access(dst_file.c_str(), F_OK) == 0) {
            remove(fileDir.c_str());
        }

        std::ifstream src(rcd_file.c_str() , std::ios::binary);
        std::ofstream dst(dst_file.c_str(), std::ios::binary);
        dst << src.rdbuf();

        res.redirect("/download/ccr.xlsx");
        });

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
}

//old download_check
// server->set_download_check([](request &req, response &res) -> bool {
//     string host = req.get_conn<cinatra::SSL>()->remote_address();
//     //检查白名单
//     host = host.substr(0, host.find(":"));
//     if (ConfigSystem::GetInstance().CheckHostIp(host) != 0) {
//         return false;
//     }
//     //下载文件根据不同url，先生成对应文件
//     auto url = string(req.get_url());

//     if (url.find("..") != string::npos || url.find("/etc") != string::npos || url.find("passwd") != string::npos) {
//     return false;
//     }

//     if (url.find("alarm_threshold.csv") != string::npos && nullptr != req.get_session().lock()) {
//         std::string lg = std::string( req.get_query_value("language"));
//         handleExportThreshold(lg);
//     }
//     if (url.find("sensor_cali.csv") != string::npos && nullptr != req.get_session().lock()) {
//         std::string lg = std::string( req.get_query_value("language"));
//         handleCaliFile(lg);
//     }
//     if (url.find("system_backup.tgz") != string::npos && nullptr != req.get_session().lock()) {
//         HandleSystemBackup();
//     }
//     if (url.find("history_alarm.csv") != string::npos && nullptr != req.get_session().lock()) {
//         std::string lg = std::string( req.get_query_value("language"));
//         HandleExportAlarm(req, res, lg);
//     }
//     if (url.find("history_data.csv") != string::npos && nullptr != req.get_session().lock()) {
//         std::string lg = std::string( req.get_query_value("language"));
//         HandleExportHistory(req, res, lg);
//     }
//     if (url.find("group_param.xlsx") != string::npos && nullptr != req.get_session().lock()) {
//         std::string lg = std::string( req.get_query_value("language"));
//         handleExportParam(req, res);
//     }
//     return true;
// });

WebAPI::~WebAPI() {}

WebAPI &WebAPI::GetInstance() {
    static WebAPI api;
    return api;
}

}
}
