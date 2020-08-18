#include "gpio.h"

#include <stdio.h>
#include <unistd.h>
#include <fcntl.h>

Gpio::Gpio(int comNum) {
    m_iComNum = comNum;
    initPort();
}

//XBUS1输出对应do1，输入对应di1；XBUS2输出对应do2，输入对应di2；XBUS3输出对应do3，输入对应di3；
bool Gpio::WriteGpio(E_GPIO_STATUS level) {
    int fd = open(outName, O_WRONLY);
    if (fd < 0) {
        return false;
    }

    write(fd, level == 0 ? "0" : "1", 2);
    close(fd);
    return true;
}

E_GPIO_STATUS Gpio::ReadGpio() {
    int fd = open(inName, O_RDONLY);
    char value[2] = {0};
    if (fd >= 0) {
        read(fd, value, 2);
        close(fd);
    }

    return (E_GPIO_STATUS) (value[0] == '0' ? 0 : 1);
}

void Gpio::initPort() {
    int INPort[4] = {206, 204, 202, 200};
    int OUTPort[4] = {192, 205, 203, 201};

    char valueBuffer[64];
    if (m_iComNum >= 0 && m_iComNum < 4) {
        sprintf(inName, "/sys/class/gpio/gpio%d/value", INPort[m_iComNum]);
        sprintf(outName, "/sys/class/gpio/gpio%d/value", OUTPort[m_iComNum]);
        if (access(inName, F_OK) != 0) {
            int fd = open("/sys/class/gpio/export", O_WRONLY);
            if (fd >= 0) {
                sprintf(valueBuffer, "%d", INPort[m_iComNum]);
                write(fd, valueBuffer, strlen(valueBuffer));
                close(fd);

                sprintf(valueBuffer, "/sys/class/gpio/gpio%d/direction", INPort[m_iComNum]);
                fd = open(valueBuffer, O_WRONLY);
                if (fd >= 0) {
                    write(fd, "in", 3);
                    close(fd);
                }
            }
        }
        if (access(outName, F_OK) != 0) {
            int fd = open("/sys/class/gpio/export", O_WRONLY);
            if (fd >= 0) {
                sprintf(valueBuffer, "%d", OUTPort[m_iComNum]);
                write(fd, valueBuffer, strlen(valueBuffer));
                close(fd);

                sprintf(valueBuffer, "/sys/class/gpio/gpio%d/direction", OUTPort[m_iComNum]);
                fd = open(valueBuffer, O_WRONLY);
                if (fd >= 0) {
                    write(fd, "out", 4);
                    close(fd);
                }
            }
        }
    }
}