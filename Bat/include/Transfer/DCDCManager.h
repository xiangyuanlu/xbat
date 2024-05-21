#pragma once
#include <functional>
#include <unordered_map>
#include <vector>
#include <memory>
#include <mutex>
#include "concurrentqueue.h"
#include <Transfer/Can.h>
#include <GroupManager.h>


const int TIMEOUT_500 = 500;
const int TIMEOUT_400 = 400;
const int TIMEOUT_300 = 300;
const int TIMEOUT_200 = 200;
const int TIMEOUT_100 = 100;
const int TIMEOUT_50 = 50;

const uint16_t CHARGE_DCDC_TYPE = 0X64;
const uint16_t DISCHARGE_DCDC_TYPE = 0X60;

const uint8_t CHARGE_DCDC_COUNT = 2;
const uint8_t DISCHARGE_DCDC_COUNT = 6;

using namespace std;

namespace Xbat {
namespace Transfer {

class CanDCDC{
public:
    CanDCDC(uint8_t add,uint16_t type);
    CanDCDC(const CanDCDC &) = delete;
    CanDCDC &operator=(const CanDCDC &) = delete;
    uint8_t GetAddr(){return address;};
    uint16_t GetType(){return type;};

private:
    int baud;
    int threshold_v;    //
    int threshold_i;    //current
    int factor;     //电压电流系数
    uint8_t address;    // DCDC address
    uint16_t type; //charge discharge
    char state;     //charge
    bool sw;        //switch
    moodycamel::ConcurrentQueue<int> alarms_;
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
    void AddDcdc(uint8_t add, uint16_t type);
    shared_ptr<CanDCDC> GetDcdc(uint8_t add, uint16_t type);

private:
    DCDCManager();

    ~DCDCManager();

    DCDCManager(const DCDCManager &) = delete;

    DCDCManager &operator=(const DCDCManager &) = delete;
    shared_ptr<Util::SocketCan> socket_can_ = nullptr;

    std::mutex mtx_chs_;
    std::mutex mtx_dischs_;
    std::unordered_map<int, shared_ptr<CanDCDC>> charge_dcdcs_;
    std::unordered_map<int, shared_ptr<CanDCDC>> discharge_dcdcs_;

    std::mutex mtxReqs_;
    std::unordered_map<uint64_t, shared_ptr<CanFrame>> req_frames_;
    moodycamel::ConcurrentQueue<shared_ptr<CanFrame>> rsp_frm_que_;
    uint16_t dcdc_type[2] = {0x60, 0x64};
};
}
}