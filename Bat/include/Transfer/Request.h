//#pragma once
//
//#include <XAssets/Biz/Transfer/Response.h>
//
//#include <condition_variable>
//#include <memory>
//#include <mutex>
//
//using namespace std;
//namespace xassets {
//
//namespace biz {
//namespace transfer {
//
//const int ModbusReadBits = 2;
//const int ModbusReadBytes = 3;
//class Request {
//  friend class PairChannel;
//  friend class ZigbeeChannel;
//
// public:
//  Request(char addr, char cmd, int reg, int num, bool zigbee = false);
//  Request(char addr, char cmd, const char *args, int length,
//          bool zigbee = false);
//  Request(char addr, char cmd, int reg, int num, const char *args, int len,
//          bool zigbee = false);
//
//  Request(char mode, const char *args, int length);
//
//  ~Request();
//
//  int Address();
//  int FuncCode();
//  shared_ptr<Response> Wait(int to);
//  string Dump();
//
// private:
//  void Ack(char *frm, int num);
//
// private:
//  char *frm;
//  int frmLen;
//  int address;
//  int funcCode;
//  shared_ptr<Response> resp;
//
//  std::mutex mtx;
//  std::condition_variable cond;
//};
//}  // namespace transfer
//}  // namespace biz
//}  // namespace xassets