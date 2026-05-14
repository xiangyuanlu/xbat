#include <Auth/AuthHandler.h>
#include <ConfigAuth.h>
#include <UserLog.h>

#include <cinatra/nlohmann_json.hpp>
#include <ConfigLanguage.h>
#include <regex>
#include <OpLog/OpLog.h>

using namespace nlohmann;
using namespace Xbat::Config;
static bool is_ssl = false;

void handleLogin(request& req, response& res) {
    json rJs;
    string account = "";
    string password = "";
//    auto host = req.get_header_value("host");
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    json body;
    try {
        body = json::parse(bodyStr);
    } catch (const std::exception&) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "bad request";
        res.set_status_and_content(status_type::bad_request, rJs.dump(),
                                   req_content_type::json);
        return;
    }

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    SPDLOG_DEBUG("-----language is :{0}", lg);
    auto& language = ConfigLanguage::GetInstance();

    int confRet = -1;
    do {
        try {
            body["account"].get_to(account);
            body["password"].get_to(password);
        } catch (const std::exception& e) {
            break;
        }

        ConfigAuth& confAuth = ConfigAuth::GetInstance();
        confRet = confAuth.Login(account, password);
        if (0 != confRet) {
            break;
        }

        auto session = res.start_session();
        session->set_data("id", string("1"));
        session->set_max_age(3600);
        // 调整 cookie 属性，使其对设备 RTC 不准 / 明文 HTTP 都健壮：
        //   - 去掉 expires：变成 session cookie，浏览器不再依赖设备时钟判断有效期，
        //     服务端仍以 time_stamp_(now+3600) 控制超时，不影响安全策略。
        //   - 非 SSL 模式去掉 secure：否则浏览器在 http:// 下根本不会保存这条 cookie。
        auto& ck = session->get_cookie();
        ck.set_max_age(-1);
        if (!is_ssl) {
            ck.set_secure(false);
        }
        rJs["error_code"] = "00";
        rJs["error_msg"] = "Succeed";

        json data;
        data["id"] = "1";
        json jsname;
        jsname["cn"] = "系统管理员";
        jsname["en"] = "Administator";
        data["name"] = jsname;
        data["account"] = "admin";
        data["session"] = session->get_id();
        rJs["data"] = data;
        res.set_status_and_content(status_type::ok, rJs.dump(),
                                   req_content_type::json);
        // OpLog::GetInstance().WriteOpLog("admin", language.Get(lg, "SYS_CONFIG"), language.Get(lg, "LOGIN"), r_addr,
        //             language.Get(lg, "SYS_LOGIN"), language.Get(lg, "SUCCESS"), "");
        OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "LOGIN", r_addr,"SYS_LOGIN",  "SUCCESS", "",lg);
        return;
    } while (false);

    if (-2 == confRet) {
        rJs["error_code"] = "98";
        rJs["error_msg"] = language.Get(lg, "LOGIN_F_TOO_MUCH");
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "LOGIN", r_addr,"LOGIN_F_ERR_TOO_MUCH",  "SUCCESS", "",lg);
    }else{
        rJs["error_code"] = "99";
        rJs["error_msg"] = language.Get(lg, "LOGIN_F");
        res.set_status_and_content(status_type::ok, rJs.dump(),req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "LOGIN", r_addr,"LOGIN_F", "SUCCESS", "", lg);
    }
}

void handleLogout(request& req, response& res) {
    // 1) 优先按 cookie 里的 session 登出（正常前端流程）。
    //    历史代码只看请求 body 的 "session" 字段，body 里没带就直接返回 200，
    //    服务端 session 仍然活着，相当于登出根本没生效。
    {
        auto ptr = req.get_session();
        auto session = ptr.lock();
        if (session != nullptr) {
            session->remove();
            session_manager::get().check_expire();
        }
    }

    // 2) 兼容老调用方式：显式带 {"session":"..."} 的 body 也允许销毁对应 session。
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    if (bodyStr != "") {
        try {
            json body = json::parse(bodyStr);
            if (body.find("session") != body.end()) {
                std::string sessionStr;
                body["session"].get_to(sessionStr);
                if (!sessionStr.empty()) {
                    auto ptr = session_manager::get().get_session(sessionStr);
                    auto session = ptr.lock();
                    if (session != nullptr) {
                        session->remove();
                        session_manager::get().check_expire();
                    }
                }
            }
        } catch (const std::exception&) {
            // 容错：畸形请求体不应导致 5xx，按未携带 session 处理。
        }
    }

    json rJs;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Succeed";

    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();

    OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "LOGOUT", r_addr,"USER_LOGOUT_SUCCESS",  "SUCCESS", "",lg);
}

void handleChangePassword(request& req, response& res) {
    json rJs;
    string old_password = "";
    string new_password = "";
    string account = "admin";
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    json body;
    try {
        body = json::parse(bodyStr);
        if (body.find("account") != body.end()) {
            body["account"].get_to(account);
        }
        body.at("old_password").get_to(old_password);
        body.at("new_password").get_to(new_password);
    } catch (const std::exception&) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "bad request";
        res.set_status_and_content(status_type::bad_request, rJs.dump(),
                                   req_content_type::json);
        return;
    }

    string r_host = (true == is_ssl) ? req.get_conn<cinatra::SSL>()->remote_address() : req.get_conn<cinatra::NonSSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto& language = ConfigLanguage::GetInstance();

    bool pwd_pat_match  = std::regex_match(new_password, std::regex("^(?=.*[a-z])(?=.*[A-Z])(?=.*\\d)(?=.*[!@#$%^&*()_=+|;:<.>/? ])[A-Za-z\\d!@#$%^&*()_=+|;:<.>/? ]{8,16}"));
    if(!pwd_pat_match) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = language.Get(lg, "PASSWD_WEAK");
        res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                 req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "CHANGE", r_addr,"PASSWD_WEAK", "FAILED", "",lg);
        return;
    }

    if(old_password == new_password) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = language.Get(lg, "PASSWD_SAME");
        res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                 req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "CHANGE",r_addr,"PASSWD_SAME", "FAILED", "",lg);
        return;
    }

    ConfigAuth& confAuth = ConfigAuth::GetInstance();
    int ch_ret = confAuth.ChangePassword(account, old_password, new_password);

    if (-2 == ch_ret) {
        rJs["error_code"] = "401";
        rJs["error_msg"] = "unauthorized";
        res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                 req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "CHANGE", r_addr,"PASSWD_ERR_TOO_MUCH", "FAILED", "",lg);
        return;
    }else if(-1 == ch_ret){
        rJs["error_code"] = "99";
        rJs["error_msg"] = "原密码错误";
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "SYS_CONFIG", "CHANGE", r_addr,"PASSWD_OLD_ERROR", "FAILED", "",lg);
        return;
    }
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void InitAuth(std::shared_ptr<cinatra::http_server> server) {
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    is_ssl = false;
    server->set_http_handler<POST>("/api/v2/auth/login", handleLogin, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/logout", handleLogout, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/change_password", handleChangePassword, check_host{}, log_user{});
}

void InitAuthSsl(std::shared_ptr<cinatra::http_ssl_server> server) {
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    is_ssl = true;
    server->set_http_handler<POST>("/api/v2/auth/login", handleLogin, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/logout", handleLogout, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/change_password", handleChangePassword, check_host{}, log_user{});
}