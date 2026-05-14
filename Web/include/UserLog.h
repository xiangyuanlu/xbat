#pragma once
#include <ConfigSystem.h>
#include <spdlog/spdlog.h>
#include <cinatra.hpp>
#include <cinatra/nlohmann_json.hpp>
#include <ConfigGlobal.h>
#include <UtilString.h>
#include <set>

using namespace cinatra;
using json = nlohmann::json;

struct check_host {
    // 拒绝任何客户端伪造的 forwarded/真实IP 头，防止经由这些头部绕过 IP 白名单 / 鉴权。
    // 设备 Web UI 自身从不下发这些头部，外部反向代理若需透传，请在网关侧而不是 Web 服务上做。
    static bool has_forwarded_header(request &req) {
        static const char* kForwardedHeaders[] = {
            "x-forwarded-for",
            "x-forwarded-host",
            "x-forwarded-proto",
            "x-forwarded-port",
            "x-forwarded",
            "forwarded",
            "x-real-ip",
            "x-client-ip",
            "x-original-forwarded-for",
            "via",
            "true-client-ip",
        };
        for (auto h : kForwardedHeaders) {
            auto v = req.get_header_value(h);
            if (!v.empty()) {
                return true;
            }
        }
        return false;
    }

    bool before(request &req, response &res) {
        string host = req.get_conn<cinatra::SSL>()->remote_address();
//        string host = string(req.get_header_value("host"));
        host = host.substr(0, host.find(":"));

        // 1) 防 IP 伪造：发现 forwarded 系头部直接拒绝，避免上游/中间件的不当透传被滥用。
        if (has_forwarded_header(req)) {
            SPDLOG_WARN("reject request with forwarded-style header, peer:{0} url:{1}",
                        host, string(req.get_url()));
            json rJs;
            rJs["error_code"] = "-97";
            rJs["error_msg"] = "forwarded header not allowed";
            res.set_status_and_content(status_type::bad_request, rJs.dump(),
                                       req_content_type::json);
            return false;
        }

        // 2) IP 白名单（基于真实 TCP 对端地址，未读任何 HTTP 头）。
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
        // 历史代码用 url.find("login")/"logout"/"online" 子串豁免认证，
        // 风险是任何含这些子串的新接口（例如 /api/v3/system/login_history）
        // 都会被意外匿名放行。改为显式 path 白名单。
        // get_url() 一般不带 query，保险起见再剥一次 '?'。
        {
            std::string path = url;
            auto qpos = path.find('?');
            if (qpos != std::string::npos) {
                path = path.substr(0, qpos);
            }
            static const std::set<std::string> kUnauthAllowed = {
                "/api/v2/auth/login",
                "/api/v2/auth/logout",
                "/api/v4/system/online",
                "/api/v4/system/gateway/online",
            };
            if (kUnauthAllowed.count(path) != 0) {
                return true;
            }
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

        // 3) 必须携带有效 session（login/logout/online 已在上面豁免）。
        //    历史代码这里把 session 判空注释掉了，导致所有 v3/v4 接口可被匿名访问。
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

        // 4) 每个 session 独立追踪"上次活跃时间"。
        //    历史代码使用 static t_last 全局共享，A 用户的请求会刷新 B 用户的超时窗口，
        //    且对单 session 也无法做空闲超时。现在把时间戳存在 session->data 里，
        //    每个 session 自己计时；test_status 是前端心跳，只读不刷新。
        int t_cfg = Xbat::Config::ConfigGlobal::GetInstance().GetWebTimeout();
        std::time_t t_now = std::time(0);
        if (!session->has("last_active")) {
            session->set_data("last_active", t_now);
        }
        if (string::npos != url.find("test_status")) {
            std::time_t t_last = session->get_data<std::time_t>("last_active");
            if (t_now - t_last > t_cfg) {
                json rJs;
                rJs["error_code"] = "401";
                rJs["error_msg"] = "unauthorized";
                res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                            req_content_type::json);
                return false;
            }
        } else {
            session->set_data("last_active", t_now);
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

