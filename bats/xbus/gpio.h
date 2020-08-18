#ifndef XBAT_GPIO_H
#define XBAT_GPIO_H

#include "../bat_define.h"

class Gpio {
public:
    Gpio(int comNum);
public:
    bool WriteGpio(E_GPIO_STATUS level);
    E_GPIO_STATUS ReadGpio();

private :
    void initPort();

private:
    int m_iComNum;
   // int intNum,outNum;
    char inName[64];
    char outName[64];
};

#endif //XBAT_GPIO_H