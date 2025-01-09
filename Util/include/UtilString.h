#pragma once

#include <string>
#include <vector>

using namespace std;
namespace Xbat {
namespace Util {

class UtilString {
public:
    static vector<string> splitString(const string &str, const string &pattern,
                                      int n = -1);

    static bool containString(const string &src, const string &patten);

    static string IntToFString(const int val, int bit);
    static string FloatToString(const float val, int bit);

    static int HexStringToInt(const string &srcStr);

    static void StringToHexIntArray(const string &inputHexStr, char *output, int len);

    static string IntArrayToString(const uint16_t *input, int len);

    static float StringToFloat(string &srcStr);

    static string ExpanString(const string &inputStr, int targetLen);

    static int DecStringToInt(const string &srcStr);

    static string Uint32ToString(uint32_t src);
    static string Uint8ToString(uint8_t src);
    static string Uint64ToString(uint64_t src);

    static string IpToStr(uint32_t ip);
    static uint32_t IpToUint(string &ip);
    static bool SubStrInsensitive(const string &src, const string &sub);
};
}
}
