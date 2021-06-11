#pragma once

#include <mutex>
#include <list>
#include <vector>
#include <SerialPort.h>
#include <Transfer/Transaction.h>
#include <Transfer/Sensor.h>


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

    shared_ptr<Sensor> GetSensor(int addr);

    shared_ptr<Response> Query(int addr, int cmd);
    shared_ptr<Request> QueryAsync(int addr, int cmd, int reg, int num);

    int AutoAddress();

    void SetAddress();

    void ClearAlarm();

    void SetConfig();

    void GetRSensorList();

    void AddPeriod(weak_ptr<Transaction> trans);
    void RemovePeriod(weak_ptr<Transaction> trans);

private:
    void recvLoop();
    void workLoop();

    int setReq(int addr, shared_ptr<Request> reqNew);
    shared_ptr<Request> getReq(int addr);

private:
    int m_rsNum;
    int m_isNum;
    int m_vsNum;

    std::mutex mtxAllReqs;
    map<int, shared_ptr<Sensor>> sensors_;

    std::mutex mtxReq;
    std::condition_variable cndReq;
    shared_ptr<Request> reqRealtime;


    std::mutex lstMtx;
    std::list<weak_ptr<Transaction>> lstPeriod;  // period query

    vector<pthread_t> vcTrdHandle;
    std::shared_ptr<Xbat::Util::SerialPort> serialPort;

};
}
}