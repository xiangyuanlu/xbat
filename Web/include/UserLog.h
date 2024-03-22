#pragma once
#include <ConfigSystem.h>
#include <spdlog/spdlog.h>
#include <cinatra.hpp>
#include <cinatra/nlohmann_json.hpp>

using namespace cinatra;
using json = nlohmann::json;

struct check_host {
    bool before(request &req, response &res) {
        string host = req.get_conn<cinatra::SSL>()->remote_address();
//        string host = string(req.get_header_value("host"));
        host = host.substr(0, host.find(":"));
        if (Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(host) != 0) {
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

        auto url = string(req.get_url());
        if (url.find("..") != string::npos || url.find("passwd") != string::npos|| url.find("shadow") != string::npos) {
            return false;
        }
        //登录时，直接返回，session未建立，不能检查session的有效性。
        if (url.find("login") != string::npos || url.find("logout") != string::npos|| url.find("online") != string::npos) {
            return true;
        }

        auto ptr = req.get_session();
        auto session = ptr.lock();
        if (session == nullptr) {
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


struct log_user {
    bool before(request &req, response &res) { return true; }

    bool after(request &req, response &res) {
        if (req.get_method() != "GET") {
            string host = req.get_conn<cinatra::SSL>()->remote_address();
            host = host.substr(0, host.find(":"));
            auto body = req.body();
            if (body.size() > 256) {
                SPDLOG_LOGGER_INFO(spdlog::get("user_op"), "host:{0} method:{1} url:{2} status:{3}",
                                   host, req.get_method(), req.get_url(), res.get_status());
            } else {
                SPDLOG_LOGGER_INFO(spdlog::get("user_op"), "host:{0} method:{1} url:{2} body:{3} status:{4}",
                                   host, req.get_method(), req.get_url(), req.body(), res.get_status());
            }

        }
        return true;
    }
};

