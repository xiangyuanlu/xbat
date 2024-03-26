#pragma once

#include <cinatra.hpp>

using namespace cinatra;

void InitAuth(std::shared_ptr<cinatra::http_server> server);
void InitAuthSsl(std::shared_ptr<cinatra::http_ssl_server> server);
