#pragma once;
#include <Sensor.h>

namespace Xbat {
class Battery : public Transaction {
public:
    Battery(int addr, float fR, shared_ptr<Xbus> xbus);
    ~Battery();

    void Collection(bool enable);

protected:
    int DO(int index) override;


private:
    shared_ptr<Xbus> xbus_;
    bool collection_;
    int addr_;
    int port_;
    shared_ptr<Sensor> sensor_;
    float fV_;
    float fR_;
    float fT_;
};
}


