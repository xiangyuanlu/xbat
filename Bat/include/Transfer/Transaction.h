#pragma once

#include <memory>
namespace Xbat {
namespace Transfer {
class Transaction : public std::enable_shared_from_this<Transaction> {
public:
    virtual int Invalidate(int mod);
};
}
}