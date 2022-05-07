#include <Auth/AuthHandler.h>
#include <ConfigAuth.h>
#include <UserLog.h>

#include <cinatra/nlohmann_json.hpp>

using namespace nlohmann;
using namespace Xbat::Config;

void handleLogin(request& req, response& res) {
    json rJs;
    string account = "";
    string password = "";
    auto sv = req.body();
    string bodyStr = string(sv.begin(), sv.end());
    json body = json::parse(bodyStr.c_str());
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
    if (-2 == confRet) {
        rJs["error_code"] = "98";
        rJs["error_msg"] = "密码错误次数过多，请2分钟后再尝试登录";
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
    }else{
        rJs["error_code"] = "99";
        rJs["error_msg"] = "登录失败，用户名或密码错误";
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
    }
}

void handleLogout(request& req, response& res) {
    auto ptr = req.get_session();
    auto session = ptr.lock();
    if (session != nullptr) {
        session->remove();
        session_manager::get().check_expire();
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

    ConfigAuth& confAuth = ConfigAuth::GetInstance();
    if (!confAuth.ChangePassword(account, old_password, new_password)) {
        rJs["error_code"] = "99";
        rJs["error_msg"] = "修改密码失败";
        res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
        return;
    }
    rJs["error_code"] = "00";
    rJs["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJs.dump(), req_content_type::json);
}

void InitAuth(std::shared_ptr<cinatra::http_ssl_server> server) {
    server->set_http_handler<POST>("/api/v2/auth/login", handleLogin, check_host{}, log_req{});
    server->set_http_handler<POST>("/api/v2/auth/logout", handleLogout, log_req{});
    server->set_http_handler<POST>("/api/v2/auth/change_password", handleChangePassword, check_req{}, log_req{});
}
