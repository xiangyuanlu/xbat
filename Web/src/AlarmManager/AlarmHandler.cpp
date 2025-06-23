#include <AlarmManager/AlarmHandler.h>
#include <AlarmManager.h>
#include <UserLog.h>
#include <ConfigSystem.h>
#include <spdlog/spdlog.h>

#include <cinatra/nlohmann_json.hpp>
using namespace nlohmann;
using namespace Xbat;
using namespace Xbat::Config;
using namespace std;

void handleAlarmLatest(request& req, response& res) {
    int32_t number = req.get_query_value<int32_t>("number");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    json rJson;
    auto& aMng = AlarmManager::GetInstance();
    rJson["data"] = aMng.GetRealTimeAlarm(group, size, number,lg);
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleAlarmHistory(request& req, response& res) {
    if (req.get_method() == "GET") {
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

    auto lgv = req.get_header_value("Accept-language");
    std::string lg = {lgv.begin(), lgv.end()};

    auto& aMng = AlarmManager::GetInstance();
    rJson["data"] = aMng.GetHistoryAlarm(group, time_start, time_end, size, number, lg);
    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    }else{//del history alarm
        AlarmManager::GetInstance().DelHistoryAlarm();
        json rJson;
        rJson["error_code"] = "00";
        rJson["error_msg"] = "Succeed";
        res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
    }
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

static int64_t tm_last = 0;
void HandleExportAlarm(request& req, response& res, const std::string&lg) {
    int64_t tm_now = std::time(NULL);
    if(0!= tm_last && tm_now - tm_last <3){
        return;
    }
    tm_last = tm_now;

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
    // if(nullptr == req.get_session().lock()){
    //     return;
    // }

    auto& aMng = AlarmManager::GetInstance();
    aMng.GetHistoryAlarm(group, time_start, time_end, fileDir,lg);
}

void InitAlarmHandler(std::shared_ptr<cinatra::http_server> server) {
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    server->set_http_handler<GET>("/api/v3/bat/alarm/list/latest", handleAlarmLatest, check_host{});//实时告警 - 获取（包括所有，和过滤）
    server->set_http_handler<GET,DEL>("/api/v3/bat/alarm/list/history", handleAlarmHistory, check_host{});//历史告警 - 根据时间过滤
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/time", handleAlarmTime, check_host{}, log_user{});//告警亮灯时长设置
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/lighting", handleAlarmLighting, check_host{}, log_user{});//告警灯亮、灭设置
}

void InitAlarmHandlerSsl(std::shared_ptr<cinatra::http_ssl_server> server){
    if(nullptr == server){
        SPDLOG_ERROR("init server null");
        return;
    }
    server->set_http_handler<GET>("/api/v3/bat/alarm/list/latest", handleAlarmLatest, check_host{});//实时告警 - 获取（包括所有，和过滤）
    server->set_http_handler<GET>("/api/v3/bat/alarm/list/history", handleAlarmHistory, check_host{});//历史告警 - 根据时间过滤
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/time", handleAlarmTime, check_host{}, log_user{});//告警亮灯时长设置
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/lighting", handleAlarmLighting, check_host{}, log_user{});//告警灯亮、灭设置
}
