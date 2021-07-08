#include <Transfer/Response.h>
#include <memory.h>

#include <iomanip>
#include <sstream>

namespace Xbat {
namespace Transfer {

Response::Response(char* frm, int len) {
    frame = new char[len];

    memcpy(frame, frm, len);
    length = len;
}
Response::~Response() {
    if (frame != nullptr) {
        delete[] frame;
    }
}

bool Response::OK() {
    if (length < 4 || frame[3] == 0xf0 || frame[3] == 0xf1) {
        return false;
    }
    return true;
}
string Response::Dump() {
    std::stringstream ss;
    ss << std::setfill('0') << std::hex;
    for (int i = 0; i < length; i++) {
        ss << std::setw(2) << static_cast<unsigned>((unsigned char)frame[i]) << " ";
    }
    return ss.str();
}

int Response::GetAddr() {
    if (frame[3] == 0xF0 || frame[3] == 0xF1) {
        return ERROR_DATA_VALUE;
    }
    return ((unsigned)(frame[2]) << 8) | (unsigned)(frame[1]);
}

int Response::GetUint16(int index) {
    if (frame[3] == 0xF0 || frame[3] == 0xF1) {
        return ERROR_DATA_VALUE;
    }
    return ((unsigned)(frame[4 + index * 2]) << 8) | (unsigned)(frame[5 + index * 2]);
}

string Response::GetCString() {
    if ((frame[1] & 0x80) != 0) return "";
    int cnt = frame[2];
    char prev = 0;
    int num = 0;
    for(int i=0;i<cnt/2;i++){
        prev = frame[3 + i*2];
        frame[3 + i*2]=frame[4 + i*2];
        frame[4 + i*2]=prev;
    }
    for (int i = 0; i < cnt; i++) {
        if (3 + i >= length) {
            break;
        }
        if (frame[3 + i] == 0) {
            break;
        }
        if(frame[3 + i] < 33 || frame[3 + i] > 125){
            frame[3 + i]='0';
        }
        num++;
    }

    if (num == 0) return "";
    return string(frame + 3, num);
}

int Response::GetBytes(int offset, char* buffer, int length) {
    for (int i = 0; i < length; i++) {
        buffer[i] = frame[offset + i];
    }
    return length;
}

string Response::GetString() {
    if ((frame[1] & 0x80) != 0) return "";
    frame[3 + frame[2]] = '\0';
    int cnt = frame[2] >> 1;
    for (int i = 0; i < cnt; i++) {
        char t = frame[3 + i * 2 + 1];
        frame[3 + i * 2 + 1] = frame[3 + i * 2] & 0x7f;
        frame[3 + i * 2] = t & 0x7f;
    }
    return string(frame + 3, frame[2]);
}
string Response::GetString(int index) {
    if ((frame[1] & 0x80) != 0) return "";
    frame[3 + frame[2]] = '\0';
    int cnt = GetUint16(3);
    // for (int i = 0; i < cnt; i++) {
    //  char t = frame[3 + index + i];
    //  frame[3 + index + i] = t & 0x7f;
    //}
    return string(frame + 3 + index, cnt);
}
int Response::GetBit(int index) {
    if ((frame[1] & 0x80) != 0) return -1;

    int byteIndex = index >> 3;

    if (byteIndex >= frame[2]) return -2;

    int bitIndex = index & 0x07;

    return (frame[3 + byteIndex] >> (bitIndex)) & 0x01;
}
}  // namespace transfer
}  // namespace biz
