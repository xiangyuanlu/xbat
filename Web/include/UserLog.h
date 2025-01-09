#pragma once
#include <ConfigSystem.h>
#include <spdlog/spdlog.h>
#include <cinatra.hpp>
#include <cinatra/nlohmann_json.hpp>
#include <ConfigGlobal.h>
#include <UtilString.h>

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
        // auto referer = req. get_header_value("Referer");
        // auto headerHost = req. get_header_value("Host");
        // if(!referer.empty()){
        //     if(headerHost.empty()){
        //         return false;
        //     }
        //     if(std::string_view::npos == referer.find(headerHost)){
        //         return false;
        //     }
        // }

        auto url = string(req.get_url());
        //登录时，直接返回，session未建立，不能检查session的有效性。
        if (url.find("login") != string::npos || url.find("logout") != string::npos|| url.find("online") != string::npos) {
            return true;
        }

        auto pms = req.queries();
        for (auto p : pms) {
            string param_val = string(p.second);
            if(true == Xbat::Util::UtilString::SubStrInsensitive(param_val,"http") || true == Xbat::Util::UtilString::SubStrInsensitive(param_val,"script")){
                SPDLOG_ERROR("param illegal param:{0} value:{1}",string(p.first), param_val);
                json rJs;
                rJs["error_code"] = "-98";
                rJs["error_msg"] = "url or param illegal";
                res.set_status_and_content(status_type::unauthorized, rJs.dump(), req_content_type::json);
                return false;
            }
        }

        bool t_out = false;
        int t_cfg = Xbat::Config::ConfigGlobal::GetInstance().GetWebTimeout();
        static std::time_t t_last = std::time(0);
        std::time_t t_now = std::time(0);

        //目前 test_status用于web自动调用，以便跳转至登录页面，调用逻辑前端实现，因此不更新超时时间
        if (string::npos != url.find("test_status")) {
            if (t_now - t_last > t_cfg ){
                t_out = true;
            }
        }else{
            t_last = t_now;
        }

        auto ptr = req.get_session();
        auto session = ptr.lock();
        // if (true == t_out || session == nullptr) {
        if (true == t_out) {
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

