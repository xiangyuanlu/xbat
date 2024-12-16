#include <Exec.h>
#include <UtilTime.h>
#include <sys/time.h>
#include <time.h>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>
#include <iomanip>

namespace Xbat {
namespace Util {

//格式："2019-07-18 12:00:00"
string UtilTime::GetSystemTime() {
    time_t now_time = time(NULL);
    tm *t_tm = localtime(&now_time);
    ostringstream ostr;
    auto formatOutput = [&](int n) {
        if (n >= 0 && n <= 9) {
            return "0" + to_string(n);
        } else {
            return to_string(n);
        }
    };
    ostr << t_tm->tm_year + 1900 << "-" << formatOutput(t_tm->tm_mon + 1) << "-"
         << formatOutput(t_tm->tm_mday) << " " << formatOutput(t_tm->tm_hour)
         << ":" << formatOutput(t_tm->tm_min) << ":"
         << formatOutput(t_tm->tm_sec);
    return ostr.str();
}


bool UtilTime::SetSysTime(const string &cur_time) {
    //设置系统时钟,将系统时钟同步到硬件时钟，系统重启后能够使用新的时间
    Exec::Run("date -s \"" + cur_time + "\"");
    Exec::Run("hwclock -uw");
    return true;
}

int UtilTime::GetSystemTimeCount() {
    chrono::time_point<chrono::system_clock, chrono::milliseconds> tp =
            chrono::time_point_cast<chrono::milliseconds>(
                    chrono::system_clock::now());
    time_t timeCount = tp.time_since_epoch().count();
    return time(&timeCount);
}

int UtilTime::GetMillisecond() {
    struct timeval tv;
    struct timezone tz;
    gettimeofday(&tv, &tz);
    return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}

//超时等待函数
void UtilTime::msleep(int ms) {
    std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

unsigned int UtilTime::GetTodayMorningCount(){
    time_t t=time(NULL);
    struct tm* tm=localtime(&t);
    tm->tm_hour = 0;
    tm->tm_min = 0;
    tm->tm_sec = 0;
    return mktime(tm);
}

string UtilTime::TimestampToString(time_t t,int nType){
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
        case 3:{
            strftime(s, 32, "%Y%m%d%H%M%S", p);
            strTime = s;
            break;
        }
    }
    return strTime;
}

int64_t UtilTime::StringToTimestamp(const string &tm, int nType){
    int64_t ret = 0;
    std::tm t_tm = {};
    std::istringstream ss(tm);
    ss >> std::get_time(&t_tm,"%Y-%m-%d");
    if(ss.fail()){
        return ret;
    }

    return mktime(&t_tm);
}

}
}
