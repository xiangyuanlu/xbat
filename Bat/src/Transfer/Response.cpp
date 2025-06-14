#include <Transfer/Response.h>
#include <memory.h>

#include <iomanip>
#include <sstream>

namespace Xbat {
namespace Transfer {

Response::Response(char* frm, int len) {
    frame_ = new char[len];

    memcpy(frame_, frm, len);
    length_ = len;
}
Response::~Response() {
    if (frame_ != nullptr) {
        delete[] frame_;
    }
}

bool Response::OK() {
    if (length_ < 4 || frame_[3] == 0xf0 || frame_[3] == 0xf1) {
        return false;
    }
    return true;
}
string Response::Dump() {
    std::stringstream ss;
    ss << std::setfill('0') << std::hex;
    for (int i = 0; i < length_; i++) {
        ss << std::setw(2) << static_cast<unsigned>((unsigned char)frame_[i]) << " ";
    }
    return ss.str();
}

int Response::GetAddr() {
    if (frame_[3] == 0xF0 || frame_[3] == 0xF1) {
        return ERROR_DATA_VALUE;
    }
    unsigned char ch1 = frame_[2];
    unsigned char ch2 = frame_[1];
    unsigned short rec = ((unsigned)(ch1 << 8) | (unsigned)(ch2));
    return rec;
}

int Response::GetUint16(int index) {
    if (frame_[3] == 0xF0 || frame_[3] == 0xF1) {
        return ERROR_DATA_VALUE;
    }
    unsigned char ch1 = frame_[5 + index * 2];
    unsigned char ch2 = frame_[4 + index * 2];
    unsigned short rec = ((unsigned)(ch1 << 8) | (unsigned)(ch2));
    return  rec;
}

int Response::GetInt16(int index) {
    if (frame_[3] == 0xF0 || frame_[3] == 0xF1) {
        return ERROR_DATA_VALUE;
    }
    unsigned char ch1 = frame_[5 + index * 2];
    unsigned char ch2 = frame_[4 + index * 2];
    short rec = ((unsigned)(ch1 << 8) | (unsigned)(ch2));
    return  rec;
}

int Response::GetByte(int offset) {
    if (offset >= length_) {
        return 0;
    }
    return frame_[offset];
}

int Response::GetBytes(int offset, char* buffer, int length) {
    for (int i = 0; i < length; i++) {
        buffer[i] = frame_[offset + i];
    }
    return length;
}


int Response::GetBit(int index) {
    if ((frame_[1] & 0x80) != 0) return -1;

    int byteIndex = index >> 3;

    if (byteIndex >= frame_[2]) return -2;

    int bitIndex = index & 0x07;

    return (frame_[3 + byteIndex] >> (bitIndex)) & 0x01;
}


int Response::GetLen(){
    return length_;
}

}  // namespace transfer
}  // namespace biz
