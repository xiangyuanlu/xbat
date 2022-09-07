#include <AlarmManager/AlarmHandler.h>
#include <AlarmManager.h>
#include <UserLog.h>
#include <ConfigSystem.h>
#include <OpLog/OpLog.h>

#include <cinatra/nlohmann_json.hpp>
using namespace nlohmann;
using namespace Xbat;
using namespace Xbat::Config;
using namespace std;

void handleAlarmLatest(request& req, response& res) {
    int32_t number = req.get_query_value<int32_t>("number");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");

    json rJson;
    auto& aMng = AlarmManager::GetInstance();
    rJson["data"] = aMng.GetRealTimeAlarm(group, size, number);
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleAlarmHistory(request& req, response& res) {
    int32_t number = req.get_query_value<int32_t>("number");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");

    int32_t time_start = 0;
    if (!req.get_query_value("time_start").empty()) {
        time_start = req.get_query_value<int32_t>("time_start");
    }
    int32_t time_end = 0;
    if (!req.get_query_value("time_end").empty()) {
        time_end = req.get_query_value<int32_t>("time_end");
    }
    json rJson;
    if (time_end < time_start) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Time param error";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }
    auto& aMng = AlarmManager::GetInstance();
    rJson["data"] = aMng.GetHistoryAlarm(group, time_start, time_end, size, number);
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleAlarmTime(request& req, response& res) {
    json rJson;
    auto &mng = AlarmManager::GetInstance();
    if (req.get_method() == "GET") {
        rJson["time"] = mng.GetAlarmTime();
    } else {
        auto body = req.body();
        string bodyStr = string(body.begin(), body.end());
        json js = json::parse(bodyStr.c_str());
        int32_t time = js["time"].get<int32_t>();
        mng.SetAlarmTime(time);
    }

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleAlarmLighting(request& req, response& res) {
    json rJson;
    auto &mng = AlarmManager::GetInstance();
    auto body = req.body();
    string bodyStr = string(body.begin(), body.end());
    json js = json::parse(bodyStr.c_str());
    int32_t action = js["action"].get<int32_t>();

    mng.SetAlarmSensorLigth(action);

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}


void HandleExportAlarm(request& req, response& res) {
    int32_t group = req.get_query_value<int32_t>("group");

    int32_t time_start = 0;
    if (!req.get_query_value("time_start").empty()) {
        time_start = req.get_query_value<int32_t>("time_start");
    }
    int32_t time_end = 0;
    if (!req.get_query_value("time_end").empty()) {
        time_end = req.get_query_value<int32_t>("time_end");
    }
    json rJson;
    if (time_end < time_start) {
        rJson["error_code"] = "99";
        rJson["error_msg"] = "Time param error";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
        return;
    }

    string fileDir = ConfigSystem::GetInstance().CurrentDir() + "/www/download/";

    if (access(fileDir.c_str(), F_OK) != 0) {
        mkdir(fileDir.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
    }
    fileDir += "history_alarm.csv";
    if (access(fileDir.c_str(), F_OK) == 0) {
        remove(fileDir.c_str());
    }

    if(nullptr == req.get_session().lock()){
        return;
    }

    auto& aMng = AlarmManager::GetInstance();
    aMng.GetHistoryAlarm(group, time_start, time_end, fileDir);

    string r_host = req.get_conn<cinatra::SSL>()->remote_address();
    std::string r_addr = r_host.substr(0, r_host.find(":"));
    OpLog::GetInstance().WriteOpLog("admin", "告警查询", "历史告警", r_addr, "导出", "成功", "");
}

void InitAlarmHandler(std::shared_ptr<cinatra::http_ssl_server> server) {
    server->set_http_handler<GET>("/api/v3/bat/alarm/list/latest", handleAlarmLatest, check_req{});//实时告警 - 获取（包括所有，和过滤）
    server->set_http_handler<GET>("/api/v3/bat/alarm/list/history", handleAlarmHistory, check_req{});//历史告警 - 根据时间过滤
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/time", handleAlarmTime, check_req{}, log_req{});//告警亮灯时长设置
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/lighting", handleAlarmLighting, check_req{}, log_req{});//告警灯亮、灭设置

}
