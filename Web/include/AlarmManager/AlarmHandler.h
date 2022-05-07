#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void HandleExportAlarm(request& req, response& res);
void InitAlarmHandler(std::shared_ptr<cinatra::http_ssl_server> server);
