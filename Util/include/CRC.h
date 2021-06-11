#pragma once

#include <string>

using namespace std;

namespace Xbat {
namespace Util {

class CRC {
public:
    static uint16_t ComputeCRC(const uint8_t *buffer, int length);
    static uint16_t CheckCRC(unsigned char *array, int length);

private:
    static uint16_t crcTable[256];
};
}
}
