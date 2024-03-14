
#pragma once

#include <string>

using namespace std;
namespace xbat {

namespace util {

class CRC16 {
 public:
  static uint16_t ComputeCRC(const uint8_t* buffer, int length);

 private:
  static uint16_t crcTable[256];
};
}
}
