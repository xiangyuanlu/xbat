#pragma once
#include <ConfigSystem.h>
#include <spdlog/spdlog.h>

#include <cinatra.hpp>
#include <cinatra/nlohmann_json.hpp>
#include <ConfigGlobal.h>

using namespace cinatra;
using json = nlohmann::json;

struct check_req {
  bool before(request &req, response &res) {
    string host = req.get_conn<cinatra::SSL>()->remote_address();
    host = host.substr(0, host.find(":"));
    if (Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(host) != 0) {
      res.set_status(status_type::not_found);
      return false;
    }
    //CRSF跨站伪造请求
    auto referer = req. get_header_value("Referer");
    auto headerHost = req. get_header_value("Host");
    if(!referer.empty()){
      if(headerHost.empty()){
        return false;
      }
      if(std::string_view::npos == referer.find(headerHost)){
        return false;
      }
    }
    //防目录遍历
    auto url = string(req.get_url());
    if (url.find("..") != string::npos) {
      return false;
    }

    bool t_out = false;
    int t_cfg = Xbat::Config::ConfigGlobal::GetInstance().GetWebTimeout();
    static std::time_t t_last = std::time(0);
    std::time_t t_now = std::time(0);
    if (t_now - t_last > t_cfg ){
      t_out = true;
    }
    //目前 test_status和system_info用于web自动调用，以便跳转至登录页面，调用逻辑前端实现。
    if (url.find("test_status") == string::npos && url.find("system_info") == string::npos) {
      t_last = t_now;
    }

    //登录时，直接返回，session未建立，不能检查session的有效性。
    if (url.find("login") != string::npos) {
      return true;
    }

    auto ptr = req.get_session();
    auto session = ptr.lock();
    if (session == nullptr || t_out) {
      json rJs;
      rJs["error_code"] = "401";
      rJs["error_msg"] = "unauthorized";
      res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                 req_content_type::json);
      return false;
    }

    return true;
  }
  bool after(request &req, response &res) { return true; }
};

struct check_host {
  bool before(request &req, response &res) {
    string host = req.get_conn<cinatra::SSL>()->remote_address();
    host = host.substr(0, host.find(":"));
    if (Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(host) != 0) {
      res.set_status(status_type::not_found);
      return false;
    }
    return true;
  }
  bool after(request &req, response &res) { return true; }
};

struct log_req {
  bool before(request &req, response &res) { return true; }
  bool after(request &req, response &res) {
    if (req.get_method() != "GET") {
      string host = req.get_conn<cinatra::SSL>()->remote_address();
      host = host.substr(0, host.find(":"));
      auto body = req.body();

      std::string filename = "";
      auto& files = req.get_upload_files();
      for (auto& file : files) {
        std::string full_file = file.get_file_path();
        auto name_pos = full_file.find_last_of("/");
        std::string file_n = full_file.substr(name_pos+1);
        filename += file_n;
        filename += ";";
      }

      auto err_msg = res.get_err_msg();
      SPDLOG_LOGGER_INFO(spdlog::get("user_op"),
                          "host:{0} method:{1} url:{2} resource:{3} status:{4} result:{5}", host,
                          req.get_method(), req.get_url(),filename ,res.get_status(), err_msg);
//      if (body.size() > 256) ;
    }
    return true;
  }
};