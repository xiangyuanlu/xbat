#pragma once


#include <cinatra/nlohmann_json.hpp>
#include <condition_variable>
#include <functional>
#include <list>
#include <memory>
#include <mutex>
#include <tuple>
#include <vector>

#include "Channel.h"

using namespace xassets::util;
using json = nlohmann::json;
namespace Xbat {

enum ZigbeeState {
  IDLE = 0,
  ZigbeeParam,
  ZigbeeSearch,
  ZigbeeWork,

};
class ZigbeeChannel : public Channel {
 public:
  ZigbeeChannel(std::string com,
                std::function<void(std::shared_ptr<ZigbeeNode> node, int sts)>
                    nodeCallback);
  ~ZigbeeChannel();

 public:
  int Start() override;
  int Stop() override;
  string ID() override;
  int Match(const string& com1, const string& com2) override;
  tuple<string, string, string> PortInfo() override;
  shared_ptr<Response> Query(int addr, int cmd, int reg, int num) override;
  shared_ptr<Request> QueryAsync(int addr, int cmd, int reg, int num) override;
  shared_ptr<Request> QueryAsync(int addr, int cmd, char* args,
                                 int len) override;
  shared_ptr<Response> Set(int addr, int cmd, char* args, int len) override;
  shared_ptr<Request> SetAsync(int addr, int cmd, int reg, int num,
                               const char* buffer, int len) override;

  int Ack(int addr, int cmd, char* args, int len);
  shared_ptr<Response> QueryZigbee(int mod, char* args, int length,
                                   int to = 500);

  void AddCallback(int index, weak_ptr<Transaction> tran);

  int SwitchMode(int mode);

  void SetSearchParam(int addr, string& name) { nextZigbeeAddr = addr; };

  int AutoSearch(int addr, string& devName, int devId);
  json JsonZigbee();

  int ModuleState();

 private:
  int moduleState = -1;
  int running = -1;
  ZigbeeState zigState = IDLE;
  std::shared_ptr<SerialPort> serialPort;
  int portID;
  std::string portName;
  std::vector<pthread_t> threadIDs;
  void recvLoop();
  void workLoop();

  std::mutex mtxReq;
  shared_ptr<Request> reqsZigbeeTemp[16];
  shared_ptr<Request> reqsZigbeePerm[16];
  static const int MaxStripNum = 256;
  shared_ptr<Request> reqs[MaxStripNum];
  shared_ptr<Request> reqs2[MaxStripNum];

  int reqsNextIndex[MaxStripNum];
  weak_ptr<Transaction> trans[MaxStripNum];

  int workTranIndex = 0;
  std::mutex mtxResp;
  std::condition_variable cvResp;
  std::list<shared_ptr<Response>> lstResp;

  // auto search
 private:
  time_t tmStart;
  std::function<void(std::shared_ptr<ZigbeeNode> node, int sts)> nodeCallback;
  int nextZigbeeAddr = 1;
  std::string nextZigbeeName = "";
  int nextZigbeeId = 1;

  std::mutex mtxNodeList;
  std::list<std::shared_ptr<ZigbeeNode>> nodeList;

 private:
  int AddResp(shared_ptr<Response> r);
  shared_ptr<Response> GetResp();
};
}  // namespace xassets
