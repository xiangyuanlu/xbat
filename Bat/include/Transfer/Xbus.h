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

enum XbusState {
    XBUS_FREE,
    XBUS_UPGRADE,//模块升级
    XBUS_ADDR,//自动编址
    XBUS_SETBR,//设置波特率
    XBUS_RTEST,//内阻测试
};

enum XbusAutoAddrState {
    ADDRESS_NONE,
    ADDRESSING,
    ADDRESSED_FAIL,
    ADDRESSED_OK,
};

class Xbus {
public:
    Xbus(int index);

    ~Xbus();

    json GetInfo();

    XbusState GetXbusStatus();
    XbusAutoAddrState GetAddressStatus();
    void SetXbusStatus(XbusState status) {xbusStatus_ = status;};//提供内阻测试时设置状态，阻塞其他操作使用？不确定需要使用

    int GetBaudrate();
    int SetBaudrate(int baudrate, int addr = 0);
    int GetProtocol();
    int SetProtocol(int protocol);
    int ExcAutoAddress();
    int SetSleep();

    shared_ptr<Response> Query(int addr, int cmd);
    shared_ptr<Response> Query(int addr, int cmd, int baudrate);
    shared_ptr<Request> Query(int addr, int cmd, int rAddr, int iAddr);
    shared_ptr<Request> QueryAsync(int addr, int cmd);
    shared_ptr<Request> QueryAsync(int addr, int cmd, int baudrate);
    shared_ptr<Request> QueryAsync(int addr, int cmd, float range);
    shared_ptr<Request> QueryAsync(int addr, int cmd, int rAddr, int iAddr);
    shared_ptr<Request> QueryAsync(int addr, int cmd, char* buf, int len);
    shared_ptr<Request> QueryAsync(int addr, int cmd, int caliPoint, float factor);

    int SetSensorAddress(int type, int addr ,int baudrate);

    shared_ptr<Sensor> GetSensor(int addr);

    tuple<int, int, int> GetSensorNum();

private:
    void recvLoop();
    void workLoop();

    int setReq(int addr, shared_ptr<Request> reqNew);
    shared_ptr<Request> getReq(int addr);

    int autoAddress();
    int setBaudrate();


private:
    int portIndex_;
    int protocol_;//protocol v2.0=0,v2.1=1,v2.2=2,v3.0=3,v3.1=4
    int baudrate_;

    int rSensorNum_;
    int iSensorNum_;
    int vSensorNum_;

    XbusAutoAddrState autoAddrStatus_;//3-已编址 2-编址失败 1-正在编址 0 - 未编址
    XbusState xbusStatus_;

    std::mutex mtxAllReqs_;
    map<int, shared_ptr<Request>> reqs_;

    std::mutex mtxAllSensor_;
    map<int, shared_ptr<Sensor>> sensors_;

    std::mutex mtxReq_;
    std::condition_variable cndReq_;
    shared_ptr<Request> reqRealtime_;


    vector<pthread_t> vcTrdHandle_;
    std::shared_ptr<Xbat::Util::SerialPort> serialPort_;

    string setBaudrateRec_;
    int setBaudrateAddr_;


    //-------TEST-------
    void SetRecData(unsigned char *data, int len);
    unsigned char tempTest_[128];
    int tempLen_ = 0;
    unsigned char sleepStatus = 0;

};
}
}