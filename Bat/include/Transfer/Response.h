#pragma once
#include <iostream>
#include <XbatDefine.h>

using namespace std;

namespace Xbat {
namespace Transfer {
class Response {
public:
    Response(char *frm, int len);

    ~Response();

public:
    string Dump();

    int GetAddr();

    int GetUint16(int index);
    int GetInt16(int index);

    int GetBit(int index);

    int GetByte(int offset);

    int GetBytes(int offset, char *buffer, int length);

    bool OK();

    int GetLen();

private:
    char *frame_;
    int length_;
};
}
}  // namespace transfer
