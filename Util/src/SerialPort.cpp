
#include <SerialPort.h>
#include <errno.h>  // Error integer and strerror() function
#include <errno.h>
#include <fcntl.h>  // Contains file controls like O_RDWR
#include <memory.h>
#include <sys/stat.h>
#include <termios.h>  // Contains POSIX terminal control definitions
#include <unistd.h>   // write(), read(), close()
#include <sys/time.h>
#include <thread>

namespace Xbat {
namespace Util {

SerialPort::SerialPort(const string &name)
        : baudrate(1200), readTimeout(1000), fdSp(-1) {
    portName = name;
}

SerialPort::~SerialPort() {
    if (fdSp > 0) {
        close(fdSp);
    }
}

int SerialPort::Open() {
    if (fdSp > 0) return 0;

    fdSp = open(portName.c_str(), O_RDWR);
    if (fdSp < 0) {
        return -1;
    }
    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fdSp, &tty) != 0) {
        return -2;
    }

    tty.c_cflag &= ~PARENB;  // Clear parity bit, disabling parity (most common)
    tty.c_cflag &= ~CSTOPB;  // Clear stop field, only one stop bit used in
    // communication (most common)
    tty.c_cflag |= CS8;      // 8 bits per byte (most common)
    tty.c_cflag &=
            ~CRTSCTS;  // Disable RTS/CTS hardware flow control (most common)
    tty.c_cflag |=
            CREAD | CLOCAL;  // Turn on READ & ignore ctrl lines (CLOCAL = 1)

    tty.c_lflag &= ~ICANON;
    tty.c_lflag &= ~ECHO;    // Disable echo
    tty.c_lflag &= ~ECHOE;   // Disable erasure
    tty.c_lflag &= ~ECHONL;  // Disable new-line echo
    tty.c_lflag &= ~ISIG;    // Disable interpretation of INTR, QUIT and SUSP
    tty.c_iflag &= ~(IXON | IXOFF | IXANY);  // Turn off s/w flow ctrl
    tty.c_iflag &= ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR |
                     ICRNL);  // Disable any special handling of received bytes

    tty.c_oflag &= ~OPOST;  // Prevent special interpretation of output bytes
    // (e.g. newline chars)
    tty.c_oflag &=
            ~ONLCR;  // Prevent conversion of newline to carriage return/line feed

    // tty.c_oflag &= ~OXTABS; // Prevent conversion of tabs to spaces (NOT
    // PRESENT ON LINUX)
    // tty.c_oflag &= ~ONOEOT;  // Prevent removal of C-d chars
    // (0x004) in output (NOT PRESENT ON LINUX)

    tty.c_cc[VTIME] =
            readTimeout / 100;  // Wait for up to 1s (10 deciseconds), returning as
    // soon as any data is received.
    tty.c_cc[VMIN] = 0;

    // Set in/out baud rate to be 9600
    switch (baudrate) {
        case 1200:
            cfsetispeed(&tty, B1200);
            cfsetospeed(&tty, B1200);
            break;
        case 2400:
            cfsetispeed(&tty, B2400);
            cfsetospeed(&tty, B2400);
            break;
        case 4800:
            cfsetispeed(&tty, B4800);
            cfsetospeed(&tty, B4800);
            break;
        case 9600:
            cfsetispeed(&tty, B9600);
            cfsetospeed(&tty, B9600);
            break;
        case 19200:
            cfsetispeed(&tty, B19200);
            cfsetospeed(&tty, B19200);
            break;
        case 38400:
            cfsetispeed(&tty, B38400);
            cfsetospeed(&tty, B38400);
            break;
        case 57600:
            cfsetispeed(&tty, B57600);
            cfsetospeed(&tty, B57600);
            break;
        case 115200:
            cfsetispeed(&tty, B115200);
            cfsetospeed(&tty, B115200);
            break;
        default:
            break;
    }

    if (tcsetattr(fdSp, TCSANOW, &tty) != 0) {
        return -3;
    }
    return 0;
}

int SerialPort::Close() {
    if (fdSp >= 0) {
        close(fdSp);
        fdSp = -1;
    }

    return 0;
}

int SerialPort::SetBaudRate(int baudrate) {
    if (fdSp < 0) {
        this->baudrate = baudrate;
        return 0;
    }
    struct termios tty;
    memset(&tty, 0, sizeof(tty));

    if (tcgetattr(fdSp, &tty) != 0) {
        return -2;
    }
    this->baudrate = baudrate;
    // Set in/out baud rate to be 9600
    switch (baudrate) {
        case 1200:
            cfsetispeed(&tty, B1200);
            cfsetospeed(&tty, B1200);
            break;
        case 2400:
            cfsetispeed(&tty, B2400);
            cfsetospeed(&tty, B2400);
            break;
        case 4800:
            cfsetispeed(&tty, B4800);
            cfsetospeed(&tty, B4800);
            break;
        case 9600:
            cfsetispeed(&tty, B9600);
            cfsetospeed(&tty, B9600);
            break;
        case 19200:
            cfsetispeed(&tty, B19200);
            cfsetospeed(&tty, B19200);
            break;
        case 38400:
            cfsetispeed(&tty, B38400);
            cfsetospeed(&tty, B38400);
            break;
        case 57600:
            cfsetispeed(&tty, B57600);
            cfsetospeed(&tty, B57600);
            break;
        case 115200:
            cfsetispeed(&tty, B115200);
            cfsetospeed(&tty, B115200);
            break;
        default:
            break;
    }

    if (tcsetattr(fdSp, TCSANOW, &tty) != 0) {
        return -3;
    }
    return 0;
}

int SerialPort::SetReadTimeout(int timeout) {
    readTimeout = timeout;
    return 0;
}

//int SerialPort::SetPortEvent(shared_ptr<SerialPortEvent> event) {
//    pEvent = event;
//
//    return 0;
//}
int SerialPort::Read(char *buffer, int length) {
    int ret = read(fdSp, buffer, length);
    if (ret == 0) {
        ret = access(portName.c_str(), F_OK);
    } else {
//        auto evt = pEvent.lock();
//        if (evt != nullptr) {
//            evt->OnReceive(const_cast<char *>(buffer), ret);
//        }
    }
    return ret;
}

int SerialPort::Write(const char *buffer, int length) {
//    auto evt = pEvent.lock();
    struct timeval sTime;
    gettimeofday(&sTime, NULL);
    long tempL = sTime.tv_sec * 1000 + sTime.tv_usec / 1000;
    if (tempL - lastSendTime < 10) {
        std::this_thread::sleep_for(10ms);
        tempL += 10;
    }
    lastSendTime = tempL;
    auto rc = write(fdSp, buffer, length);

//    if (evt != nullptr) {
//        evt->OnSend(const_cast<char *>(buffer), length);
//    }

    return rc;
}
}
}