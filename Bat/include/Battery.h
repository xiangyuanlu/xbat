#pragma once;
#include <Transfer/Xbus.h>

using namespace Xbat::Transfer;
namespace Xbat {
class Battery : public Transaction {
public:
    Battery(int addr, float fR, shared_ptr<Xbus> xbus);
    ~Battery();

protected:
    int DO() override;


private:
    shared_ptr<Xbus> xbus_;
    int addr_;
    int port_;
    float fV_;
    float fR_;
    float fT_;
};
}


