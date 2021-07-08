//采集模块分组
#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void handleCaliFile();
void InitXbusHandler(std::shared_ptr<cinatra::http_server> server);

