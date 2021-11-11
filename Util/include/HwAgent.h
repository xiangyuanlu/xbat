#pragma once

#include <fstream>
#include <memory>
#include <string>

#define DEFAULT_I2C_BUS "/dev/i2c-1"
#define DEFAULT_EEPROM_ADDR 0x50 /* the 24C16 sits on i2c address 0x50 */
#define DEFAULT_NUM_PAGES 8
/* we default to a 24C16 eeprom which has 8  pages */
#define BYTES_PER_PAGE 256 /* one eeprom page is 256 byte */
#define MAX_BYTES 8        /* max number of bytes to write in one chunk */

using namespace std;
namespace Xbat {

namespace Util {

class HwAgent {
public:
    static HwAgent& GetInstance();
    int GetSN(string& sn);
    string& GetMAC(int n);

private:
    string sn_;
    string mac0_;
    string mac1_;
    int errorCode_;
    int CheckSN();
    int E2promRead(unsigned int addr, unsigned char* buffer, int length);

private:
    HwAgent();
    ~HwAgent();
    HwAgent(const HwAgent&) = delete;
    HwAgent& operator=(const HwAgent&) = delete;
};
}
}
