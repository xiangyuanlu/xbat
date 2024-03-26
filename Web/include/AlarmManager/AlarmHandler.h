#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void HandleExportAlarm(request& req, response& res, const std::string&lg= "zh-CN"); //req can not carry Accept-language
void InitAlarmHandler(std::shared_ptr<cinatra::http_server> server);
void InitAlarmHandlerSsl(std::shared_ptr<cinatra::http_ssl_server> server);
