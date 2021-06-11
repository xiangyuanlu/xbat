#pragma once

#include <memory>
#include <string>

using namespace std;

namespace Xbat {
namespace Util {

class SerialPort {
public:
    SerialPort(const string &name);

    ~SerialPort();

    int Open();

    int Close();

    int SetBaudRate(int baudrate);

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
