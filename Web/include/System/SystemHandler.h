//采集模块分组
#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void HandleSystemBackup();

void InitSystemHandler(std::shared_ptr<cinatra::http_server> server);

