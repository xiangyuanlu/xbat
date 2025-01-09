#include <UtilString.h>
#include <iostream>
#include <sstream>
#include <iomanip>
#include <math.h>
#include <algorithm>

namespace Xbat {
namespace Util {

vector<string> UtilString::splitString(const string &str, const string &pattern, int n) {
    vector<string> resultVec;
    if (str.size() == 0) {
        return resultVec;
    }
    //方便截取最后一段数据
    string strs = str;
    size_t size = strs.size();

    size_t offset = strs.find(pattern);
    if (!containString(str, pattern)) {
        resultVec.push_back(str);
        return resultVec;
    }
    int i = 0;

    while (offset != string::npos) {
        //匹配到，则将位置之前的数据全部推入数组，如：src:123abc123，patten:abc，则将123推入数组
        if (offset != 0) {
            string x = strs.substr(0, offset);
            resultVec.push_back(x);
            i++;
            if (n > 0 && i == n) {
                resultVec.push_back(strs.substr(offset + pattern.size(), strs.size()));
                break;
            }

            //去掉拿掉的数据 以及 匹配到字段，继续寻找剩余数据
            strs = strs.substr(offset, strs.size());
            offset = strs.find(pattern);
        } else {
            // src头就被匹配到，则去掉匹配头
            strs = strs.substr(pattern.size(), strs.size());

            //继续寻找剩余数据是否会被匹配到
            offset = strs.find(pattern);
            //若找不到，则将剩余数据推入数组
            if (offset == string::npos && strs.size() > 0) {
                resultVec.push_back(strs);
            }
        }
    }

    return resultVec;
}

bool UtilString::containString(const string &src, const string &patten) {
    if (src.size() == 0 || patten.size() == 0) {
        return false;
    }
    if (src.find(patten) != string::npos) {
        return true;
    }
    return false;
}

string UtilString::IntToFString(const int val, int bit) {
    std::string str = to_string(val);
    if(str.length() < bit){
        str = std::string(bit - str.length(), '0') + str;
    }
    return str;
}

string UtilString::FloatToString(const float val, int bit) {
    stringstream ss;
    ss << fixed << setprecision(bit) << val;
    return ss.str();
}

int UtilString::HexStringToInt(const string &srcStr) {
    char *end;
    return static_cast<int>(strtol(srcStr.c_str(), &end, 16));
}

void UtilString::StringToHexIntArray(const string &inputHexStr, char *output, int len) {
    for (int i = 0; i < inputHexStr.size(); i += 2) {
        string ss = inputHexStr.substr(i, 2);
        int data = HexStringToInt(ss);
        if (i / 2 >= len) {
            return;
        }
        output[i / 2] = (char) data;
    }
}

string UtilString::IntArrayToString(const uint16_t *input, int len) {
    std::stringstream ss;
    ss << std::setfill('0') << std::hex << std::uppercase;
    for (int i = 0; i < len; i++) {
        ss << std::setw(2) << static_cast<unsigned>((unsigned char) ((input[i] >> 8) & 0xff));
        ss << std::setw(2) << static_cast<unsigned>((unsigned char) (input[i] & 0xff));
    }
    return ss.str();
}

float UtilString::StringToFloat(string &data) {
    float f;
    istringstream iss(data);
    iss >> f;
    return f;
}

string UtilString::ExpanString(const string &inputStr, int targetLen){
    int len = inputStr.length();
    if(len > targetLen){
        return inputStr;
    }
    string expanStr (' ', targetLen - len);
    return inputStr + expanStr;
}

int UtilString::DecStringToInt(const string &srcStr) {
    char *end;
    return static_cast<int>(strtol(srcStr.c_str(), &end, 10));
}



string UtilString::Uint32ToString(uint32_t src){
    std::ostringstream ss;
    ss << "0x" << std::setfill('0') <<std::setw(8) << std::hex << src;
    return  ss.str();

}
string UtilString::Uint8ToString(uint8_t src){
    std::ostringstream ss;
    ss << "0x" << std::setfill('0') <<std::setw(2) << std::hex << src;
    return  ss.str();
}

string UtilString::Uint64ToString(uint64_t src){
    std::ostringstream ss;
    ss << "0x" << std::setfill('0') <<std::setw(16) << std::hex << src;
    return  ss.str();
}

string UtilString::IpToStr(uint32_t ip){
    std::ostringstream ss;
    ss << (ip & 0xff) << ".";
    ss << ((ip >> 8) & 0xff) << ".";
    ss << ((ip >> 16) & 0xff) << ".";
    ss << ((ip >> 24) & 0xff);
    return  ss.str();
}

uint32_t UtilString::IpToUint(string &ip){
    vector<string> strs = splitString(ip, ".");
    if(4 != strs.size()){
        return 0;
    }
    uint32_t ret  = 0;
    uint32_t tmp = stoul(strs[3],nullptr, 0);
    tmp = tmp & 0x000000ff;
    tmp = tmp <<24;
    ret = ret | tmp;

    tmp = stoul(strs[2],nullptr, 0);
    tmp = tmp & 0x000000ff;
    tmp = tmp <<16;
    ret = ret | tmp;

    tmp = stoul(strs[1],nullptr, 0);
    tmp = tmp & 0x000000ff;
    tmp = tmp <<8;
    ret = ret | tmp;

    tmp = stoul(strs[0],nullptr, 0);
    tmp = tmp & 0x000000ff;
    ret = ret | tmp;

    return ret;
}

bool CharCompare(char c1, char c2){
    return std::tolower(c1) == std::tolower(c2);
}

bool UtilString::SubStrInsensitive(const string &src, const string &sub){
    auto it = std::search(src.begin(), src.end(),sub.begin(),sub.end(), CharCompare);
    return it != src.end();
}

}
}
