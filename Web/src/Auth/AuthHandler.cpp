#include <Auth/AuthHandler.h>
#include <ConfigAuth.h>
#include <UserLog.h>

#include <cinatra/nlohmann_json.hpp>
#include <ConfigLanguage.h>
#include <regex>
#include <OpLog/OpLog.h>

using namespace nlohmann;
using namespace Xbat::Config;

void handleLogin(request& req, response& res) {
    json rJs;
    string account = "";
    string password = "";
//    auto host = req.get_header_value("host");
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    json body = json::parse(bodyStr.c_str());

    string r_host = req.get_conn<cinatra::SSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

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
        rJs["error_code"] = "00";
        rJs["error_msg"] = "Succeed";

        json data;
        data["id"] = "1";
        data["name"] = "系统管理员";
        data["account"] = "admin";
        data["session"] = session->get_id();
        rJs["data"] = data;
        res.set_status_and_content(status_type::ok, rJs.dump(),
                                   req_content_type::json);
        return;
    } while (false);
    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};
    auto &language = ConfigLanguage::GetInstance();

    if (-2 == confRet) {
        rJs["error_code"] = "98";
        rJs["error_msg"] = language.Get(lg, "LOGIN_F_TOO_MUCH");
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
    }else{
        rJs["error_code"] = "99";
        rJs["error_msg"] = language.Get(lg, "LOGIN_F");
        res.set_status_and_content(status_type::ok, rJs.dump(),req_content_type::json);
    }
}

void handleLogout(request& req, response& res) {
    string sessionStr = "";
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    if (bodyStr != "") {
        json body = json::parse(bodyStr.c_str());
        if (body.find("session") != body.end()) {
            body["session"].get_to(sessionStr);
            auto ptr = session_manager::get().get_session(sessionStr);
            auto session = ptr.lock();
            if (session != nullptr) {
                session->remove();
                session_manager::get().check_expire();
            }
        }
    }

    json rJs;
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Succeed";

    res.set_status_and_content(status_type::ok, rJs.dump(),
                               req_content_type::json);
}

void handleChangePassword(request& req, response& res) {
    json rJs;
    string old_password = "";
    string new_password = "";
    string account = "";
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    json body = json::parse(bodyStr.c_str());

    if (body.find("") != body.end()) {
        body["account"].get_to(account);
    } else {
        account = "admin";
    }
    body["old_password"].get_to(old_password);
    body["new_password"].get_to(new_password);

    string r_host = req.get_conn<cinatra::SSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));

    bool pwd_pat_match  = std::regex_match(new_password, std::regex("^(?=.*[a-z])(?=.*[A-Z])(?=.*\\d)(?=.*[!@#$%^&*()_=+|;:<.>/? ])[A-Za-z\\d!@#$%^&*()_=+|;:<.>/? ]{8,16}"));
    if(!pwd_pat_match) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "新密码安全强度不够,请重新设置,包含大写字母,小写字母,数字,特殊字符";
        res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                 req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "系统配置", "修改", r_addr,
                                  "修改密码失败：密码强度不够", "失败", "");
        return;
    }

    if(old_password == new_password) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "新密码和旧密码一样,请重新设置";
        res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                 req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "系统配置", "修改", r_addr,
                                  "修改密码失败：新旧密码一样", "失败", "");
        return;
    }

    ConfigAuth& confAuth = ConfigAuth::GetInstance();
    int ch_ret = confAuth.ChangePassword(account, old_password, new_password);

    if (-2 == ch_ret) {
        rJs["error_code"] = "401";
        rJs["error_msg"] = "unauthorized";
        res.set_status_and_content(status_type::unauthorized, rJs.dump(),
                                 req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "系统配置", "修改", r_addr,
                                  "修改密码失败：密码错误次数过多", "失败", "");
        return;
    }else if(-1 == ch_ret){
        rJs["error_code"] = "99";
        rJs["error_msg"] = "原密码错误";
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
        OpLog::GetInstance().WriteOpLog("admin", "系统配置", "修改", r_addr,
                                  "修改密码失败", "失败", "");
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
    server->set_http_handler<POST>("/api/v2/auth/login", handleLogin, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/logout", handleLogout, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/change_password", handleChangePassword, check_host{}, log_user{});
}

void InitAuthSsl(std::shared_ptr<cinatra::http_ssl_server> server) {
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    server->set_http_handler<POST>("/api/v2/auth/login", handleLogin, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/logout", handleLogout, check_host{}, log_user{});
    server->set_http_handler<POST>("/api/v2/auth/change_password", handleChangePassword, check_host{}, log_user{});
}