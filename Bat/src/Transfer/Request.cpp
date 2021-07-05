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
  for (int i = 0; i < frmLen_; i++) {
    ss << std::setw(2) << static_cast<unsigned>((unsigned char)frm_[i]) << " ";
  }
  return ss.str();
}

Request::Request(char addr, char cmd)
    : address_(addr),cmd_(cmd) {
    frm_ = new char[6];
    frmLen_ = 6;

    frm_[0] = 0xAB;
    frm_[1] = (addr >> 0) & 0xff;
    frm_[2] = (addr >> 8) & 0xff;
    frm_[3] = cmd;
    auto crc = CRC::CheckCRC((unsigned char*)frm_, 4);
    frm_[4] = (crc >> 0) & 0xff;
    frm_[5] = (crc >> 8) & 0xff;
}

Request::Request(char addr, char cmd, int rAddr, int iAddr)
        : address_(addr),cmd_(cmd) {
    frm_ = new char[10];
    frmLen_ = 10;

    frm_[0] = 0xAB;
    frm_[1] = 0x00;
    frm_[2] = 0x00;
    frm_[3] = cmd;
    frm_[4] = (rAddr >> 0) & 0xff;
    frm_[5] = (rAddr >> 8) & 0xff;
    frm_[6] = (iAddr >> 0) & 0xff;
    frm_[7] = (iAddr >> 8) & 0xff;
    auto crc = CRC::CheckCRC((unsigned char*)frm_, 8);
    frm_[8] = (crc >> 0) & 0xff;
    frm_[9] = (crc >> 8) & 0xff;
}

shared_ptr<Response> Request::Wait(int to) {
  std::unique_lock<std::mutex> lk(mtx_);

  cond_.wait_for(lk, to * 1ms, [this] { return resp_ != nullptr; });

  return resp_;
}

Request::~Request() {
  if (frm_ != nullptr) {
    delete[] frm_;
  }
}

int Request::Address() { return address_; }



void Request::Ack(char *frm, int num) {
  std::lock_guard<std::mutex> lk(mtx_);
  resp_ = make_shared<Response>(frm, num);

  cond_.notify_all();
}

}
}
