#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include "concurrentqueue.h"
#include <Transfer/Can.h>

const int TIMEOUT_500 = 500;
const int TIMEOUT_400 = 400;
const int TIMEOUT_300 = 300;
const int TIMEOUT_200 = 200;
const int TIMEOUT_100 = 100;
const int TIMEOUT_50 = 50;

using namespace std;

namespace Xbat {
namespace Transfer {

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
    void ProcessRsp();

    void AddReq(shared_ptr<CanFrame> req);
    shared_ptr<CanFrame> GetReq(uint64_t pair_id);
    void RmReq(uint64_t pair_id);
private:
    DCDCManager();

    ~DCDCManager();

    DCDCManager(const DCDCManager &) = delete;

    DCDCManager &operator=(const DCDCManager &) = delete;
    shared_ptr<Util::SocketCan> socket_can_ = nullptr;
    std::unordered_map<int, shared_ptr<CanDCDC>> can_devs_;

    std::mutex mtxReqs_;
    std::unordered_map<uint64_t, shared_ptr<CanFrame>> req_frames_;
    moodycamel::ConcurrentQueue<shared_ptr<CanFrame>> rsp_frm_que_;
};
}
}

