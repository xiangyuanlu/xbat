#pragma once

#include <string>

#include <cstdint>

using namespace std;

namespace Xbat {
namespace Util {

class CRC {
public:
    static unsigned short int ComputeCRC(const uint8_t *buffer, int length);
    static unsigned short int CheckCRC(unsigned char *array, int length);

};
}
}
