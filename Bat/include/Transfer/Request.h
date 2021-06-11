#pragma once

#include <Transfer/Response.h>

#include <condition_variable>
#include <memory>
#include <mutex>

using namespace std;

namespace Xbat {
namespace Transfer {

const int ModbusReadBits = 2;
const int ModbusReadBytes = 3;
class Request {
  friend class Xbus;

 public:
  Request(char addr, char cmd);


  ~Request();

  int Address();

  shared_ptr<Response> Wait(int to);
  string Dump();

 private:
  void Ack(char *frm, int num);

 private:
  char *frm;
  int frmLen;
  int address;
  int funcCode;
  shared_ptr<Response> resp;

  std::mutex mtx;
  std::condition_variable cond;
};
}  // namespace transfer
}  // namespace biz
