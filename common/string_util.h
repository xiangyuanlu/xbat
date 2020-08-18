#ifndef STRING_UTILS_H
#define STRING_UTILS_H
#include <string.h>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>

#include "lib/log/log.h"

using namespace std;
using namespace xbrother;

/*------------------------------字符串与容器---------------------------------*/
//根据patten将str切割并去除patten，返回切割后的数组, n: 分隔次数
vector<string> SplitString(const string &str, const string &pattern, int n = -1);
vector<string> SplitStringByIndex(const string &str, const string &pattern, int index = 1);
bool StringToMap(const string &src, map<string, string> &mapResult);
string VectorToString(const std::vector<string> vctString);
/*------------------------------字符串分隔---------------------------------*/
//获取分隔后的数组长度
int GetSplitStringLen(const string &str, const string &pattern);
//删除str中的所有delStr字符串
string StripString(const string &str, const string &delStr);
//若str头部包含delStr，则删除
string StripLeft(const string &str, const string &delStr);
//若str尾部包含delStr，则删除
string StripRight(const string &str, const string &delStr);
//将原字符串srcStr中的srcPattern，替换为destPatten
string ReplaceString(const string &srcStr, const string &srcPattern, const string &destPatten);
/*-------------------------------字符串和数字转化------------------------------*/
//将十六进制的数字字符串转化为数值型变量
int HexStringToInt(const string &srcStr);
//将十进制的数字字符串转化为数值型变量
int DecStringToInt(const string &srcStr);
//将string转化成十六进制char数组
void StringToHexIntArray(const string &inputHexStrr, char *output);
//将s中的内容转成16进制字符串形式
void ToHexString(unsigned char *s, int n, char *output, bool addSpace = false);
//int数据转hex string，255->FF
string IntToHexString(unsigned int d);
float ToFloat(string &data);
/*---------------------------------大小写转化------------------------------------------*/
//将str转化为小写
string ToLower(const string &str);
//将str转化为大写
string ToUpper(const string &str);

/*----------------------------------字符串比较-----------------------------------------*/
bool StringStartWith(const string &src, const string &header);
bool StringEndWith(const string &src, const string &tail);
bool ContainString(const string &src, const string &patten);
bool is_pre_gt_post(const string &pre_id, const string &post_id);

/*------------------------------------------------------------------------------*/
//浮点数的小数位控制
float FloatRound(float data, int dotSize);
float FloatLimit(float data, int dotSize);
// 1.0 -> 3f800000
void FloatToHex(float HEX, string &str);
//3f800000  -> 1.0
float HexStringToFloat(string &sData);

#endif //STRING_UTILS_H

