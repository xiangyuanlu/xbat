
#include "WzSerialPort.h"
#include <errno.h>  // Error integer and strerror() function
#include <fcntl.h>  // Contains file controls like O_RDWR
#include <sys/stat.h>
#include <termios.h>  // Contains POSIX terminal control definitions
#include <unistd.h>   // write(), read(), close()
#include <sys/time.h>
#include <string.h>
#include <thread>
#include <memory>
#include <string>
#include "../crc.h"

using namespace xbrother;
using namespace std;
namespace xbrother{
    namespace transfer {

        int WzSerialPort::open(char synchronizeflag) {
            if (pHandle > 0) return pHandle;

            pHandle = ::open(commName_.c_str(), O_RDWR);
            if (pHandle < 0) {
                return -1;
            }
            struct termios tty;
            memset(&tty, 0, sizeof(tty));

            if (tcgetattr(pHandle, &tty) != 0) {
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

            tty.c_cc[VTIME] = 1;  // Wait for up to 1s (10 deciseconds), returning as
            // soon as any data is received.
            tty.c_cc[VMIN] = 0;

            // Set in/out baud rate to be 9600
            switch (baudrate_) {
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

            if (tcsetattr(pHandle, TCSANOW, &tty) != 0) {
                return -3;
            }
            return pHandle;
        }
        //重新连接
        bool WzSerialPort::reconnection() {
            if(pHandle != -1){
                return true;
            }
            if(open() <= 0){
                return false;
            }
            return true;
        }

        void WzSerialPort::close() {
            if (pHandle > 0) {
                ::close(pHandle);
                pHandle = -1;
            }
        }

        //刷新读的缓冲区
        bool WzSerialPort::flushRreadBuffer() {
           if(!reconnection()){
               return false;
           }
           //调用api清空缓存区
           tcflush(pHandle,TCIOFLUSH);
           return true;
        }

        //超时读
        int WzSerialPort::send(const void *buf,int len){
            //重新连接
            if(!reconnection()){
                return -1;
            }

            auto rc = write(pHandle, buf, len);
            return rc;
        }
        void WzSerialPort::reset_timeout(int timeout) {
            timeout_ = timeout;
        }

        void WzSerialPort::reset(std::string commName, int baudrate, int parity, std::string addr, int databit,
                                 int stopbit, int flow_control, int timeout) {
            timeout_ = timeout;
            commName_ = commName;
            baudrate_ = baudrate;
            parity_ = parity;
            addr_ = addr;
            databit_ = databit;
            stopbit_ = stopbit;
            flow_control_= flow_control;
            if(pHandle != -1){
                close();
                open();
                return;
            }
            if(pHandle  == -1){
                open();
            }
        }

        int WzSerialPort::receive(void *buf,int maxlen){
            unsigned char* cBuf = (unsigned char*)buf;
            if(!reconnection()){
                return -1;
            }
            auto ReadData = [&] (char *buffer, int length) {
                int ret = read(pHandle, buffer, length);
                if (ret == 0) {
                    ret = access(commName_.c_str(), F_OK);
                }
                return ret;
            };

            int iCount = 0;
            int dataLen = 0;
            while (iCount < timeout_) {
                iCount += 100;
                char tb[128] = {0};
                int len = ReadData(tb, 128);
                if (len <= 0) {
                    continue;
                } else {
                    for (int i = 0; i < len; i++) {
                        cBuf[dataLen++] = tb[i];
                        if (dataLen >= maxlen) {
                            return dataLen;
                        }
                    }
                }
                if(cBuf[0] == 0xab) {
                    unsigned short int crcCheck = CheckCRC((unsigned char *) cBuf, dataLen - 2);
                    unsigned short int crcValue = (unsigned short int)(cBuf[dataLen - 1] << 8 | cBuf[dataLen - 2]);
                    if (crcCheck == crcValue) {
                        return dataLen;
                    }
                }
            }
            return dataLen;
        }
    }
}

