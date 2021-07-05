#pragma once

#include <list>
#include <vector>
#include <SerialPort.h>
#include <Transfer/Sensor.h>
#include <Transfer/Request.h>

#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

namespace Xbat {
namespace Transfer {
class Xbus {
public:
    Xbus(int index);

    ~Xbus();

    json GetInfo();

    int GetPort();
    int GetXbusStatus();
    void SetXbusStatus(int status);

    shared_ptr<Response> Query(int addr, int cmd);
    shared_ptr<Request> Query(int addr, int cmd, int rAddr, int iAddr);
    shared_ptr<Request> QueryAsync(int addr, int cmd);

    int ExcAutoAddress();

    void SetAddress();

    void ClearAlarm();

    int SetConfig(int protocol, int bandrate);

    int GetProtocol();

    int GetBandrate();

    int GetStatus();

    shared_ptr<Sensor> GetSensor(int addr);

    tuple<int, int, int> GetSensorNum();

private:
    void recvLoop();
    void workLoop();

    int setReq(int addr, shared_ptr<Request> reqNew);
    shared_ptr<Request> getReq(int addr);

    int autoAddress();


private:
    int portIndex_;
    int protocol_;//protocol v2.0=0,v2.1=1,v2.2=2,v3.0=3,v3.1=4

    int rSensorNum_;
    int iSensorNum_;
    int vSensorNum_;

    int autoAddressStatus_;//3-已编址 2-编址失败 1-正在编址 0 - 未编址
    int xbusStatus_;//0=FREE, 1=BUSY

    std::mutex mtxAllReqs_;
    map<int, shared_ptr<Request>> reqs_;

    std::mutex mtxAllSensor_;
    map<int, shared_ptr<Sensor>> sensors_;

    std::mutex mtxReq_;
    std::condition_variable cndReq_;
    shared_ptr<Request> reqRealtime_;


    vector<pthread_t> vcTrdHandle_;
    std::shared_ptr<Xbat::Util::SerialPort> serialPort_;

};
}
}