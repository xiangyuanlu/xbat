#pragma once
#include <iostream>

using namespace std;

namespace Xbat {
namespace Transfer {
class Response {
public:
    Response(char *frm, int len);

    ~Response();

public:
    string Dump();

    int GetUint16(int index);

    int GetBit(int index);

    string GetString();

    string GetCString();

    int GetBytes(int offset, char *buffer, int length);

    bool OK();

    string GetString(int index);

private:
    char *frame;
    int length;
};
}
}  // namespace transfer
