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

Request::Request(int addr, char cmd)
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

Request::Request(int addr, char cmd, int baudrate)
        : address_(addr),cmd_(cmd) {
    frm_ = new char[7];
    frmLen_ = 7;

    frm_[0] = 0xAB;
    frm_[1] = (addr >> 0) & 0xff;
    frm_[2] = (addr >> 8) & 0xff;
    frm_[3] = cmd;
    switch (baudrate) {
        case 1200:
            frm_[4] = 0x01;
            break;
        case 2400:
            frm_[4] = 0x02;
            break;
        case 4800:
            frm_[4] = 0x03;
            break;
        case 9600:
            frm_[4] = 0x04;
            break;
        default:
            frm_[4] = 0x01;
            break;
    }

    auto crc = CRC::CheckCRC((unsigned char*)frm_, 5);
    frm_[5] = (crc >> 0) & 0xff;
    frm_[6] = (crc >> 8) & 0xff;
}

Request::Request(int addr, char cmd, float range)
        : address_(addr),cmd_(cmd) {
    int r = range;
    frm_ = new char[8];
    frmLen_ = 8;

    frm_[0] = 0xAB;
    frm_[1] = (addr >> 0) & 0xff;
    frm_[2] = (addr >> 8) & 0xff;
    frm_[3] = cmd;
    frm_[4] = (r >> 0) & 0xff;
    frm_[5] = (r >> 8) & 0xff;
    auto crc = CRC::CheckCRC((unsigned char*)frm_, 6);
    frm_[6] = (crc >> 0) & 0xff;
    frm_[7] = (crc >> 8) & 0xff;
}


Request::Request(int addr, char cmd, int rAddr, int iAddr)
        : address_(addr),cmd_(cmd) {
    frm_ = new char[10];
    frmLen_ = 10;

    frm_[0] = 0xAB;
    frm_[1] = (addr >> 0) & 0xff;
    frm_[2] = (addr >> 8) & 0xff;
    frm_[3] = cmd;
    frm_[4] = (rAddr >> 0) & 0xff;
    frm_[5] = (rAddr >> 8) & 0xff;
    frm_[6] = (iAddr >> 0) & 0xff;
    frm_[7] = (iAddr >> 8) & 0xff;
    auto crc = CRC::CheckCRC((unsigned char*)frm_, 8);
    frm_[8] = (crc >> 0) & 0xff;
    frm_[9] = (crc >> 8) & 0xff;
}

Request::Request(int addr, char cmd, char* buf, int len)
        : address_(addr),cmd_(cmd) {
    frm_ = new char[4 + len];
    frmLen_ = 4 + len;

    frm_[0] = addr;
    frm_[1] = cmd;
    for (int i = 0; i < len; i++) {
        frm_[2 + i] = buf[i];
    }
    auto crc = CRC::ComputeCRC((const unsigned char*)frm_, 2 + len);
    frm_[2 + len] = (crc >> 0) & 0xff;
    frm_[3 + len] = (crc >> 8) & 0xff;
}

Request::Request(int addr, char cmd, int cp, float factor)
        : address_(addr),cmd_(cmd) {
    frm_ = new char[12];
    frmLen_ = 12;

    frm_[0] = 0xAB;
    frm_[1] = (addr >> 0) & 0xff;
    frm_[2] = (addr >> 8) & 0xff;
    frm_[3] = cmd;
    //2v,cp = 0, cannot cali
    // if (cp == 0) {
    //     frm_[4] = 0xff;
    //     frm_[5] = 0xff;
    //     frm_[6] = 0x00;
    //     frm_[7] = 0x00;
    //     frm_[8] = 0x80;
    //     frm_[9] = 0x3f;
    // } else {
        unsigned int data = *(unsigned int *)&factor;

        frm_[4] = (cp >> 0) & 0xff;
        frm_[5] = (cp >> 8) & 0xff;
        frm_[6] = data & 0x000000ff;
        frm_[7] = (data & 0x0000ff00)>> 8;
        frm_[8] = (data & 0x00ff0000)>> 16;
        frm_[9] = (data & 0xff000000)>> 24;
    // }

    auto crc = CRC::CheckCRC((unsigned char*)frm_, 10);
    frm_[10] = (crc >> 0) & 0xff;
    frm_[11] = (crc >> 8) & 0xff;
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

int Request::Address() {
    if(0x35 == frm_[3]) {
        return frm_[3];
    }

    int req_addr = frm_[1];
    if(0xFE == frm_[1] || 0xFD == frm_[1]){
        req_addr = (req_addr << 8) | frm_[0];
        return req_addr;
    }
    else{
        req_addr = (req_addr << 8) | frm_[2];
        if(0x80 == frm_[2] || 0x90 == frm_[2]) {   // group i module, response no cmd
            return req_addr;
        }
        req_addr = (req_addr << 8) | frm_[3];
    }
    return req_addr;
}

void Request::Ack(char *frm, int num) {
  std::lock_guard<std::mutex> lk(mtx_);
  resp_ = make_shared<Response>(frm, num);

  cond_.notify_all();
}

}
}
