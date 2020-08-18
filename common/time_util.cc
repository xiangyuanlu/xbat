#include <time.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sstream>
#include <iostream>
#include <chrono>
#include <sys/time.h>
#include <thread>

#include "time_util.h"
#include "string_util.h"
#include "shell_util.h"
#include "file_util.h"
#include "json/CJsonObject.h"
using namespace std;
using  namespace chrono;

string TimestampToString(time_t t,int nType){
    t = t + 28800; //偏移八个时区
    struct tm *p;
    char s[32];
    string strTime = "";
    p = gmtime(&t);
    switch (nType){
        case 0:{
            strftime(s, 32, "%Y-%m-%d %H:%M:%S", p);
            strTime = s;
            break;
        }
        case 1:{
            strftime(s, 32, "%Y-%m-%d", p);
            strTime = s;
            break;
        }
        case 2:{
            strftime(s, 32, "%H:%M:%S", p);
            strTime = s;
            break;
        }
    }
    return strTime;
}
unsigned int GetTodayMorningCount(){
    time_t t=time(NULL);
    struct tm* tm=localtime(&t);
    tm->tm_hour = 0;
    tm->tm_min = 0;
    tm->tm_sec = 0;
    return mktime(tm);
}

bool SetSysTimeInfo(const S_SysTimeInfo &timeInfo) {
    //设置时区
    if (timeInfo.time_zone_file.size() > 0) {
        string content;
        if (!ReadFile(timeInfo.time_zone_file, content)) {
            Errorf("ReadFile fail:%s", timeInfo.time_zone_file.c_str());
            return false;
        }
        CJsonObject contentObj(content);
        string timezonePath;
        if (!contentObj["timezone"].Get(timeInfo.time_zone, timezonePath)) {
            Errorf("Get time_zone fail:%s", timeInfo.time_zone.c_str());
            return false;
        }

        string cmd = "ln -sf " + timezonePath + " /etc/localtime";
        ExecCmdWithoutResult(cmd);
        ExecCmdWithoutResult("hwclock -uw");
    }

    //设置时钟
    if (timeInfo.cur_time.size() > 0) {
        //设置系统时钟 //将系统时钟同步到硬件时钟，系统重启后能够使用新的时间
        ExecCmdWithoutResult("date -s \"" + timeInfo.cur_time + "\" && hwclock -uw");
    }

    return true;
}

//格式："2019-07-18 12:00:00"
string GetSystemTime() {
    time_t now_time = time(NULL);
    tm * t_tm = localtime(&now_time);
    ostringstream ostr;
    auto formatOutput = [&](int n) {
        if (n >= 0 && n <= 9) {
            return "0" + to_string(n);
        } else {
            return to_string(n);
        }
    };
    ostr << t_tm->tm_year + 1900 << "-" << formatOutput(t_tm->tm_mon + 1) << "-" << formatOutput(t_tm->tm_mday)
         << " " << formatOutput(t_tm->tm_hour) << ":" << formatOutput(t_tm->tm_min) << ":" << formatOutput(t_tm->tm_sec);
    return ostr.str();
}

//带有星期的时间格式
string GetSystemTimeWithWeek() {
    vector<string> wday = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
    vector<string> wday2 = {"星期天", "星期一", "星期二", "星期三", "星期四", "星期五", "星期六"};
    time_t now_time = time(NULL);
    tm * t_tm = localtime(&now_time);
    auto formatOutput = [&](int n) {
        if (n >= 0 && n <= 9) {
            return "0" + to_string(n);
        } else {
            return to_string(n);
        }
    };
    ostringstream ostr;
    ostr << t_tm->tm_year + 1900 << "-" << formatOutput(t_tm->tm_mon + 1) << "-" << formatOutput(t_tm->tm_mday)
         << " " << formatOutput(t_tm->tm_hour) << ":" <<formatOutput(t_tm->tm_min) << ":" << formatOutput(t_tm->tm_sec) << " " << wday2[t_tm->tm_wday];
    return ostr.str();
}

int GetTimeCount(int h, int m, int s) {
    return (h * 60 * 60 + m * 60 + s);
}

int GetSystemTimeCount() {
    chrono::time_point<chrono::system_clock, chrono::milliseconds> tp = chrono::time_point_cast<chrono::milliseconds>(chrono::system_clock::now());
    time_t timeCount = tp.time_since_epoch().count();
    return time(&timeCount);
    //string result;
    //ExecCmdWithResultNoEndl("date +%s", result);
    //return DecStringToInt(result);
}

int GetMillisecond() {
    struct timeval tv;
    struct timezone tz;
    gettimeofday(&tv, &tz);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}
bool GetTimeZone(const string &time_zone_file, string &time_zone_number) {
    string result;
    if (!CanAccess("/etc/localtime")) {
        Errorf("/etc/localtime not exist");
        return false;
    }
    ExecCmdWithResultNoEndl("ls -l /etc/localtime", result);
    std::vector<string> vctResult = SplitString(result, " ");
    string cur_time_zone_path = vctResult[vctResult.size() - 1];

    string content;
    if (!ReadFile(time_zone_file, content)) {
        Errorf("ReadFile fail:%s", time_zone_file.c_str());
        return false;
    }
    CJsonObject contentObj(content);
    string temp_timezone_path;

    for (int i = 1; i <= 51; i++) {
        string key = to_string(i);
        if (!contentObj["timezone"].Get(key, temp_timezone_path)) {
            Errorf("Get time_zone fail:%s", key.c_str());
            return false;
        }
        if (temp_timezone_path == cur_time_zone_path) {
            time_zone_number = key;
            break;
        }
    }

    return true;
}

//超时等待函数
void msleep(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}