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
