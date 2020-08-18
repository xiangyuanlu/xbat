#include "string_util.h"
#include <sstream>
#include <iomanip>
/*------------------------------字符串与容器切换---------------------------------*/
//支持=、:
//example:X_GU_SID=XSS_sODZzY6m67filloFkn04u8vovYp9Z99gt2f4bXIwd0DooVg; USER_ID=1; ACCOUNT=YWRtaW4=; USER_NAME=57O757uf566h55CG5ZGY; THEME=default; X_PRODUCT=au; MODE=0
bool StringToMap(const string &src, map<string, string> &mapResult) {
    if (!ContainString(src, ":") && !ContainString(src, "=")) {
        return false;
    }

    //1 剥离空格
    string srcBk = StripString(src, " ");
    //2.使用封号切割出各个字段
    std::vector<string> vctString = SplitString(srcBk, ";");
    int equalPos, colonPos, pos;
    string key, value;
    //3.提取出各个key value
    for (auto &tempString : vctString) {
        equalPos = tempString.find("=");
        colonPos = tempString.find(":");
        if (equalPos == string::npos && colonPos == string::npos) {
            continue;
        }

        if (equalPos != string::npos && colonPos != string::npos) {
            if (equalPos <= colonPos) {
                pos = equalPos;
            } else {
                pos = colonPos;
            }
        } else if (equalPos != string::npos) {
            pos = equalPos;
        } else {
            pos = colonPos;
        }
        key = tempString.substr(0, pos);
        value = tempString.substr(pos + 1, tempString.size());
        mapResult[key] = value;
    }
    return true;
}

vector<string> SplitString(const string &str, const string &pattern, int n) {
    vector<string> resultVec;
    if (str.size() == 0) {
        return resultVec;
    }
    //方便截取最后一段数据
    string strs = str;
//    size_t size = strs.size();

    size_t offset = strs.find(pattern);
    if (!ContainString(str, pattern)) {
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
            //src头就被匹配到，则去掉匹配头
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

std::vector<string> SplitStringByIndex(const string &str, const string &pattern, int index) {
    std::vector<string> resultVec;
    if (str.size() == 0 || index < 1 || !ContainString(str, pattern)) {
        return resultVec;
    }

    string strs = str;
    size_t offset = strs.find(pattern);
    if (offset == 0 && index == 1) {
        resultVec.push_back(strs.substr(pattern.size(), strs.size()));
        return resultVec;
    }

    int i = 0;
    while (offset != string::npos) {
        i++;
        if (i == index) {
            string x = strs.substr(0, offset);
            resultVec.push_back(x);
            resultVec.push_back(strs.substr(offset + pattern.size(), strs.size()));
            break;
        }

        //继续寻找剩余数据
        offset = strs.find(pattern, offset+pattern.size());
    }

    return resultVec;
}

//剥除delStr
string StripString(const string &srcStr, const string &delStr) {
    if (!ContainString(srcStr, delStr)) {
        return srcStr;
    }

    vector<string> vctResult = SplitString(srcStr, delStr);
    string result = "";

    for (auto &temp : vctResult) {
        result += temp;
    }
    return result;
}

/*以下情况返回原字符串：
 * 1、输入为空
 * 2、原字符串找不到相关匹配
 * */
string ReplaceString(const string &srcStr, const string &srcPattern, const string &destPatten) {
    if (srcStr.size() == 0 || srcPattern.size() == 0 || destPatten.size() == 0) {
        return srcStr;
    }
    if (!ContainString(srcStr, srcPattern)) {
        return srcStr;
    }
    std::vector<string> vctResult = SplitString(srcStr, srcPattern);
    string destStr = vctResult[0];
    for (int idx = 1; idx < vctResult.size(); idx++) {
        destStr += destPatten + vctResult[idx];
    }
    return destStr;
}

string StripLeft(const string &srcStr, const string &delStr) {
    if (!StringStartWith(srcStr, delStr)) {
        return "";
    }

    string result = srcStr.substr(delStr.size(), srcStr.size());
    return result;
}

string StripRight(const string &srcStr, const string &delStr) {
    if (!StringEndWith(srcStr, delStr)) {
        return srcStr;
    }

    int pos = srcStr.rfind(delStr);
    string result = srcStr.substr(0, pos);
    return result;
}

string VectorToString(const std::vector<string> vctString) {
    string ret = "";
    for (int i = 0; i < vctString.size(); i++) {
        ret += vctString[i];
        if (i < vctString.size() - 1) {
            ret += ",";
        }
    }
    return ret;
}
/*-------------------------------字符串和数字转化------------------------------*/

int HexStringToInt(const string &srcStr) {
    char *end;
    return static_cast<int>(strtol(srcStr.c_str(), &end, 16));
}

int DecStringToInt(const string &srcStr) {
    char *end;
    return static_cast<int>(strtol(srcStr.c_str(), &end, 10));
}

void StringToHexIntArray(const string &inputHexStr, char *output) {
    for (int i = 0; i < inputHexStr.size(); i += 2) {
        string ss = inputHexStr.substr(i, 2);
        int data = HexStringToInt(ss);
        output[i/2] = (char)data;
    }
}

void ToHexString(unsigned char *s, int n, char *output, bool addSpace) {
    for (int i = 0; i < n; i++) {
        if (addSpace) {
            sprintf(output + 3 * i, "%02X ", *(s + i));
        } else {
            sprintf(output + 2 * i, "%02X", *(s + i));
        }
    }
}

string IntToHexString(unsigned int d) {
    int width = 0;
    if (d < 0x100) {
        width = 2;
    } else if (d < 0x10000) {
        width = 4;
    } else if (d < 0x1000000) {
        width = 6;
    } else if (d <= 0xFFFFFFFF) {
        width = 8;
    } else {
        return "";
    }
    stringstream ioss;
    string temp;
    ioss << std::hex << d;
    ioss >> temp;
    string s(width - temp.size(), '0');
    s += temp;
    s = ToUpper(s);

    return s;
}

/*---------------------------------大小写转化------------------------------------------*/
string ToLower(const string &str) {
    string str_c = str;
    transform(str_c.begin(), str_c.end(), str_c.begin(), ::tolower);
    return str_c;
}

string ToUpper(const string &str) {
    string str_c = str;
    transform(str_c.begin(), str_c.end(), str_c.begin(), ::toupper);
    return str_c;
}

/*----------------------------------字符串比较-----------------------------------------*/
bool StringStartWith(const string &src, const string &header) {
    return src.compare(0, header.size(), header) == 0;
}

bool StringEndWith(const string &src, const string &tail) {
    if (src.size() < tail.size()) {
        return false;
    }
    return src.compare(src.size() - tail.size(), tail.size(), tail) == 0;
}

bool ContainString(const string &src, const string &patten) {
    if (src.size() == 0 || patten.size() == 0) {
        return false;
    }
    if (src.find(patten) != string::npos) {
        return true;
    }
    return false;
}

bool is_pre_gt_post(const string &pre_id, const string &post_id) {
    std::vector<string> preVct = SplitString(pre_id, "_");
    std::vector<string> postVct = SplitString(post_id, "_");
    if (preVct.size() != 3 || postVct.size() != 3) {
        return false;
    }

    for (int i = 0; i < 3; i++) {
        if (preVct[i].compare(postVct[i]) > 0) {
            return true;
        } else if (preVct[i].compare(postVct[i]) < 0) {
            return false;
        }
    }
    return false;
}

float ToFloat(string &data) {
    float f;
    istringstream iss(data);
    iss >> f;
    return f;
}

float FloatLimit(float data, int dotSize) {
    int n = 1;
    for (int i = 0;i < dotSize; i++) {
        n *= 10;
    }
    int temp1 = data * n;

    float temp2 = temp1 / (n * 1.0);
    return temp2;
}

float FloatRound(float data, int dotSize) {
    if (dotSize == 2) {
        data += 0.005;
    }
    if (dotSize == 3) {
        data += 0.0005;
    }
    stringstream ss;
    ss<<fixed<<setprecision(dotSize)<<data;
    float f;
    ss>>f;
    return f;
}

void FloatToHex(float HEX, string &str) {
    unsigned char p[5] = {0};
    unsigned int data = *(unsigned int *)&HEX;
    p[3] = (data & 0xff000000)>> 24;
    p[2] = (data & 0x00ff0000)>> 16;
    p[1] = (data & 0x0000ff00)>> 8;
    p[0] = data & 0x000000ff;
    char newP[10];
    ToHexString(p, 4, newP,false);
    newP[8]=0;
    str = newP;
    return;
}

//3f800000  -> 1.0
float HexStringToFloat(string &sData) {
    int num = sData.size() / 2;
    unsigned char *p = new unsigned char[num];
    for (int i = 0; i < num; i++) {
        string temp = sData.substr(i * 2, 2);
        p[num - i - 1] = HexStringToInt(temp);
    }

    float ret = *((float *)p);
    delete[] p;
    return ret;
}
