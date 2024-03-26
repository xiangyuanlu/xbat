//采集模块分组
#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void InitXbusHandler(std::shared_ptr<cinatra::http_server> server);
void InitXbusHandlerSsl(std::shared_ptr<cinatra::http_ssl_server> server);

