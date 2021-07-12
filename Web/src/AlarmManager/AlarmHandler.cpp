#include <AlarmManager/AlarmHandler.h>
#include <AlarmManager.h>
#include <UserLog.h>

#include <cinatra/nlohmann_json.hpp>
using namespace nlohmann;
using namespace Xbat;
using namespace std;

void handleAlarmLatest(request& req, response& res) {
    json rJson;
    int32_t number = req.get_query_value<int32_t>("number");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");

    auto& aMng = AlarmManager::GetInstance();

    json jsData;
    json jsList;
    jsData["list"] = jsList;
    rJson["data"] = jsData;

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void handleAlarmHistory(request& req, response& res) {
    json rJson;
    int32_t time_start = req.get_query_value<int32_t>("time_start");
    int32_t time_end = req.get_query_value<int32_t>("time_end");
    int32_t number = req.get_query_value<int32_t>("number");
    int32_t size = req.get_query_value<int32_t>("size");
    int32_t group = req.get_query_value<int32_t>("group");

    auto& aMng = AlarmManager::GetInstance();

    json jsData;
    json jsList;
    jsData["list"] = jsList;
    rJson["data"] = jsData;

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

    rJson["error_code"] = "00";
    rJson["error_msg"] = "Succeed";
    res.set_status_and_content(status_type::ok, rJson.dump(), req_content_type::json);
}

void InitAlarmHandler(std::shared_ptr<cinatra::http_server> server) {
    server->set_http_handler<GET>("/api/v3/bat/alarm/list/latest", handleAlarmLatest);//实时告警 - 获取（包括所有，和过滤）
    server->set_http_handler<GET>("/api/v3/bat/alarm/list/history", handleAlarmHistory);//历史告警 - 根据时间过滤
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/time", handleAlarmTime, check_host{}, log_user{});//告警亮灯时长设置
    server->set_http_handler<GET, POST>("/api/v3/bat/alarm/lighting", handleAlarmLighting, check_host{}, log_user{});//告警灯亮、灭设置

}
