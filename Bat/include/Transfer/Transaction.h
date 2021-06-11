#pragma once
#include <Transfer/Response.h>

#include <memory>
namespace Xbat {
namespace Transfer {
class Transaction : public std::enable_shared_from_this<Transaction> {
public:
    virtual int DO();

    virtual int DO(std::shared_ptr<Response> resp);
};
}
}