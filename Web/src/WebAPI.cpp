#include <AlarmManager/AlarmHandler.h>
#include <Auth/AuthHandler.h>
#include <BatManager/GroupHandler.h>
#include <BatManager/XbusHandler.h>
#include <ConfigGlobal.h>
#include <ConfigSystem.h>
#include <WebAPI.h>
#include <cmrc/cmrc.hpp>
#include <OpLog/OpLog.h>
#include <fstream>
#include <cinatra/nlohmann_json.hpp>
#include <thread>
#include <spdlog/spdlog.h>

CMRC_DECLARE(ssl);

using namespace nlohmann;
using namespace Xbat::Config;
using namespace cinatra;
namespace Xbat {
namespace Web {

std::string CurrentDir() {
    char buffer[128];
    int i;
    int rslt = readlink("/proc/self/exe", buffer, 128);
    if (rslt < 0 || (rslt >= 128)) {
        return nullptr;
    }
    buffer[rslt] = '\0';
    for (i = rslt; i >= 0; i--) {
        if (buffer[i] == '/') {
            buffer[i + 1] = '\0';
            break;
        }
    }

    return string(buffer);
}

WebAPI::WebAPI() {
  //   server =
  //       std::make_shared<http_server>(std::thread::hardware_concurrency() +
  //       2);

  server = std::make_shared<http_ssl_server>(std::thread::hardware_concurrency() + 2);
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
    auto fs = cmrc::ssl::get_filesystem();
    auto cfgSsl = fs.open("ssl/server.crt");
    std::string crt_str = cfgSsl.cbegin();
    cfgSsl = fs.open("ssl/server.key");
    std::string key_str = cfgSsl.cbegin();
    SPDLOG_TRACE("server cert len1:{0} len2:{1}", crt_str.size(), key_str.size());

    server->set_ssl_conf_with_str(crt_str, key_str);
    server->enable_http_cache(true);  // set global cache
    server->set_res_cache_max_age(86400);
    server->set_cache_max_age(86400);

    server->set_static_dir(confGbl.GetWWWPath());

    std::string up_dir = confGbl.GetUploadPath();
    if (access(up_dir.c_str(), F_OK) != 0) {
        mkdir(up_dir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }else{
        chmod(up_dir.c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    }
    server->set_upload_dir(up_dir);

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

    if (url.find("alarm_threshold.csv") != string::npos) {
      handleExportThreshold(req, res);
    }
    if (url.find("sensor_cali.csv") != string::npos) {
      handleCaliFile(req, res);
    }
    if (url.find("system_backup.tgz") != string::npos) {
      HandleSystemBackup(req, res);
    }
    if (url.find("history_alarm.csv") != string::npos) {
      HandleExportAlarm(req, res);
    }
    if (url.find("history_data.csv") != string::npos) {
      HandleExportHistory(req, res);
    }
    if (url.find("group_param.xlsx") != string::npos) {
      handleExportParam(req, res);
    }
    return true;
  });

  server->set_http_handler<GET>(
      "/", [](request &req, response &res) { res.redirect("/index.html"); });

  InitAuth(server);
  InitXbusHandler(server);
  InitGroupManager(server);
  InitSystemHandler(server);
  InitAlarmHandler(server);
  SPDLOG_TRACE("before server listen ip:{0} port:{1}", confGbl.GetWebIP(), confGbl.GetWebPort());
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

}  // namespace Web
}  // namespace Xbat
