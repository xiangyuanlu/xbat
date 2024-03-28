//采集模块分组
#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void HandleSystemBackup(request& req, response& res);

bool SystemUpdate();

void InitSystemHandler(std::shared_ptr<cinatra::http_server> server);
void InitSystemHandlerSsl(std::shared_ptr<cinatra::http_ssl_server> server);

