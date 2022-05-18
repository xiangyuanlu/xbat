#include <AlarmManager/AlarmHandler.h>
#include <Auth/AuthHandler.h>
#include <BatManager/GroupHandler.h>
#include <BatManager/XbusHandler.h>
#include <ConfigGlobal.h>
#include <ConfigSystem.h>
#include <WebAPI.h>
#include <cmrc/cmrc.hpp>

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
    //先判断或新建Config目录，这个目录是很多配置共用的
    string fullPath = CurrentDir() + "/Config";
    if (access(fullPath.c_str(), F_OK) != 0) {
        mkdir(fullPath.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
    }
    //判断或创建 .ssl目录
    fullPath += "/.ssl";
    if (access(fullPath.c_str(), F_OK) != 0) {
        mkdir(fullPath.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
    }

    std::vector<std::string> file_vec;
    file_vec.clear();
    file_vec.push_back("server.crt");
    file_vec.push_back("server.key");

    for (auto & fileName : file_vec){
      std::string file_full = fullPath + "/" + fileName;
      bool fileOk = true;

      SPDLOG_ERROR("------web api need file:{0}", file_full);
      if (access(file_full.c_str(), F_OK) != 0) {
        fileOk = false;
        } else {
        struct stat statbuf;
        stat(file_full.c_str(), &statbuf);
        int size = statbuf.st_size;
        if (size <= 0) {
            fileOk = false;
        }
      }

     if (!fileOk) {
        auto fs = cmrc::ssl::get_filesystem();
        std::string resource_file = "ssl/" + fileName;
        if (access(file_full.c_str(), F_OK) != 0){
          auto cfgYaml = fs.open(resource_file);
          int fd = open(file_full.c_str(), O_RDWR | O_CREAT, 0660);
          if (fd >= 0) {
            write(fd, cfgYaml.cbegin(), cfgYaml.size());
            ::close(fd);
            system("sync");
          }
        }
     }
    }

  std::string crt_path = "/xbrother/app/xbat/Config/.ssl/server.crt";
  std::string key_path = "/xbrother/app/xbat/Config/.ssl/server.key";

  if (access(crt_path.c_str(), F_OK) != 0) {
    SPDLOG_ERROR("server.crt does not exist, please check");
  }
  if (access(key_path.c_str(), F_OK) != 0) {
    SPDLOG_ERROR("server.key does not exist, please check");
  }

  server->set_ssl_conf({crt_path, key_path});
  ConfigGlobal &confGbl = ConfigGlobal::GetInstance();

  server->enable_http_cache(true);  // set global cache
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
