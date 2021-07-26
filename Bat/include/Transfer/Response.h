#pragma once
#include <iostream>

#define INIT_DATA_VALUE -99999 //数据初始值
#define ERROR_DATA_VALUE -99998 //数据采集错误返回值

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

private:
    char *frame_;
    int length_;
};
}
}  // namespace transfer
