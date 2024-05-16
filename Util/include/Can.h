#pragma once

#include <memory>
#include <string>

using namespace std;

namespace Xbat {
namespace Util {

class Can {
public:
    Can(const string &name);

    ~Can();

    int Open();

    int Close();

    int SetReadTimeout(int timeout);

    int Read(char *buffer, int length);

    int Write(const char *buffer, int length);

private:
    string portName;
    int fdSp;
    int baudrate;
    int readTimeout;
    long lastSendTime = 0;
};
}
}
