#pragma once

#include <list>
#include <vector>
#include <SerialPort.h>
#include <Transfer/Transaction.h>
#include <Transfer/Request.h>
#include <Transfer/Response.h>

#include <cinatra/nlohmann_json.hpp>
using json = nlohmann::json;

namespace Xbat {
namespace Transfer {
class Xbus {
public:
    Xbus(int index);

    ~Xbus();

    json GetInfo();

    int GetIndex();

    shared_ptr<Response> Query(int addr, int cmd);
    shared_ptr<Request> QueryAsync(int addr, int cmd, int reg, int num);

    int AutoAddress();

    void SetAddress();

    void ClearAlarm();

    void SetConfig();

    void GetRSensorList();

    void AddPeriod(weak_ptr<Transaction> trans);
    void RemovePeriod(weak_ptr<Transaction> trans);

    int GetProtocol();
private:
    void recvLoop();
    void workLoop();

    int setReq(int addr, shared_ptr<Request> reqNew);
    shared_ptr<Request> getReq(int addr);

private:
    int portIndex_;
    int protocol_;

    int rSensorNum_;
    int iSensorNum_;
    int vSensorNum_;

    std::mutex mtxAllReqs_;
    map<int, shared_ptr<Request>> reqs;

    std::mutex mtxReq_;
    std::condition_variable cndReq_;
    shared_ptr<Request> reqRealtime_;


    std::mutex lstMtx_;
    std::list<weak_ptr<Transaction>> lstPeriod_;  // period query

    vector<pthread_t> vcTrdHandle_;
    std::shared_ptr<Xbat::Util::SerialPort> serialPort_;

};
}
}