#pragma once

#include <Transfer/Response.h>

#include <condition_variable>
#include <memory>
#include <mutex>

using namespace std;

namespace Xbat {
namespace Transfer {

class Request {
  friend class Xbus;

 public:
  Request(int addr, char cmd);

  Request(int addr, char cmd, int baudrate);

  Request(int addr, char cmd, float range);

  Request(int addr, char cmd, int rAddr, int iAddr);

  Request(int addr, char cmd, char* buf, int len);

  Request(int addr, char cmd, int cp, float factor);

  ~Request();

  int Address();

  shared_ptr<Response> Wait(int to);
  string Dump();

 private:
  void Ack(char *frm, int num);

 private:
  char *frm_;
  int frmLen_;
  int address_;
  int cmd_;
  shared_ptr<Response> resp_;

  std::mutex mtx_;
  std::condition_variable cond_;
};
}  // namespace transfer
}  // namespace biz
