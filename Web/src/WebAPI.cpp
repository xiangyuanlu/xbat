#include <AlarmManager/AlarmHandler.h>
#include <Auth/AuthHandler.h>
#include <BatManager/GroupHandler.h>
#include <BatManager/XbusHandler.h>
#include <ConfigGlobal.h>
#include <ConfigSystem.h>
#include <WebAPI.h>

#include <cinatra/nlohmann_json.hpp>
#include <thread>

using namespace nlohmann;
using namespace Xbat::Config;
using namespace cinatra;
namespace Xbat {
namespace Web {

WebAPI::WebAPI() {
  //   server =
  //       std::make_shared<http_server>(std::thread::hardware_concurrency() +
  //       2);
  server = std::make_shared<http_ssl_server>(
      std::thread::hardware_concurrency() + 2);
  server->set_ssl_conf(
      {"/xbrother/data/ssl/server.crt", "/xbrother/data/ssl/server.key"});

  ConfigGlobal &confGbl = ConfigGlobal::GetInstance();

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
    if (url.find("alarm_threshold.csv") != string::npos) {
      handleExportThreshold();
    }
    if (url.find("sensor_cali.csv") != string::npos) {
      handleCaliFile();
    }
    if (url.find("system_backup.tgz") != string::npos) {
      HandleSystemBackup();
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
