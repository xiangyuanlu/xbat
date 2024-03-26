#pragma once

#include <cinatra.hpp>
#include <memory>
#include <System/SystemHandler.h>

using namespace cinatra;
using namespace std;

namespace Xbat {
namespace Web {

class WebAPI {
public:
    static WebAPI &GetInstance();

private:
    std::shared_ptr<http_server> server;
    std::shared_ptr<http_ssl_server> server_ssl;

    WebAPI();

    ~WebAPI();

    WebAPI(const WebAPI &) = delete;

    WebAPI &operator=(const WebAPI &) = delete;
};
}
}
