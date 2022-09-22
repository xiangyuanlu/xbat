#pragma once
#include <ConfigSystem.h>
#include <spdlog/spdlog.h>
#include <cinatra.hpp>

using namespace cinatra;

struct check_host {
    bool before(request &req, response &res) {
        string host = req.get_conn<cinatra::SSL>()->remote_address();
//        string host = string(req.get_header_value("host"));
        host = host.substr(0, host.find(":"));
        if (Xbat::Config::ConfigSystem::GetInstance().CheckHostIp(host) == 0) {
            return true;
        }
        //防目录遍历
        auto url = string(req.get_url());
        if (url.find("..") != string::npos || url.find("passwd") != string::npos|| url.find("shadow") != string::npos) {
            return false;
        }

        return false;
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

