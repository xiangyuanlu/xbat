#pragma once

#include <string>

using namespace std;

namespace Xbat {
namespace Util {

class CTime {
public:
    //获取时区
    static int GetTimeZone(const string &time_zone_file);

    static bool SetTimeZone(const string &time_zone_file, int time_zone);

    //获取系统当前时间, ex: 2019-07-18 12:00:00
    static string GetSystemTime();

    //将时间转化为秒数
    static int GetTimeCount(int h, int m, int s);

    //获取系统当前时间的时间戳, ex: 1567099364
    static int GetSystemTimeCount();

    static int GetMillisecond();

    static string GetSystemTimeWithWeek();

    static bool SetSysTime(const string &cur_time);

    static unsigned int GetTodayMorningCount();

    static string TimestampToString(time_t t, int nType = 0);

    //超时等待函数
    static void msleep(int ms);
};
}
}
