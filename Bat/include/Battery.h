#pragma once;
#include <Transfer/Transaction.h>

using namespace Xbat::Transfer;
namespace Xbat {
class Battery : public Transaction {
public:
    Battery(int port, int addr, float r_value);
    ~Battery();

protected:
    int DO() override;

    int DO(std::shared_ptr<Response> resp) override;
};
}


