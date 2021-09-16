//采集模块分组
#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void handleExportThreshold();
void HandleExportHistory(request& req, response& res);

void InitGroupManager(std::shared_ptr<cinatra::http_server> server);

