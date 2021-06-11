#include <Transfer/Request.h>
#include <CRC.h>

#include <iomanip>
#include <sstream>

using namespace Xbat::Util;
namespace Xbat {
namespace Transfer {

string Request::Dump() {
  std::stringstream ss;
  ss << std::setfill('0') << std::hex;
  for (int i = 0; i < frmLen; i++) {
    ss << std::setw(2) << static_cast<unsigned>((unsigned char)frm[i]) << " ";
  }
  return ss.str();
}

Request::Request(char addr, char cmd)
    : address(addr),funcCode(cmd) {
    frm = new char[6];
    frmLen = 6;

    frm[0] = 0xAB;
    frm[1] = (addr >> 0) & 0xff;
    frm[2] = (addr >> 8) & 0xff;
    frm[3] = cmd;
    auto crc = CRC::CheckCRC((unsigned char*)frm, 4);
    frm[4] = (crc >> 0) & 0xff;
    frm[5] = (crc >> 8) & 0xff;
}

shared_ptr<Response> Request::Wait(int to) {
  std::unique_lock<std::mutex> lk(mtx);

  cond.wait_for(lk, to * 1ms, [this] { return resp != nullptr; });

  return resp;
}

Request::~Request() {
  if (frm != nullptr) {
    delete[] frm;
  }
}

int Request::Address() { return address; }



void Request::Ack(char *frm, int num) {
  std::lock_guard<std::mutex> lk(mtx);
  resp = make_shared<Response>(frm, num);

  cond.notify_all();
}

}
}
