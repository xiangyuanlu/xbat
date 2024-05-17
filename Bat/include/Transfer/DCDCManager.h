#pragma once
#include <functional>
#include <SocketCan.h>
#include <unordered_map>
#include <vector>
#include <memory>

using namespace std;

namespace Xbat {
namespace Transfer {
#define SRC_ADD_MASK 0x000007F8
#define DST_ADD_MASK 0x0007F800
class CanDCDC{
public:
    CanDCDC(int add,char dir);
    CanDCDC(const CanDCDC &) = delete;
    CanDCDC &operator=(const CanDCDC &) = delete;

private:
    int address;    // DCDC address
    int baud;
    char direction; //charge discharge
    char state;     //charge
    bool sw;        //switch
    int threshold_v;    //
    int threshold_i;    //current
    int factor;     //电压电流系数
    std::vector<int> alarms_;
};

class DCDCManager {
public:
    static DCDCManager &GetInstance();
    int CanDetect();
    void StartDetect();
    void DischargeStart(float v, float i);
    void DischargeStop();
    void RecvLoop();

private:
    DCDCManager();

    ~DCDCManager();

    DCDCManager(const DCDCManager &) = delete;

    DCDCManager &operator=(const DCDCManager &) = delete;
    shared_ptr<Util::SocketCan> socket_can_ = nullptr;
    std::unordered_map<int, shared_ptr<CanDCDC>> can_devs_;
};
}
}

