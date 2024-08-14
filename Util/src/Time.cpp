#include <Exec.h>
#include <Time.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include <yaml-cpp/yaml.h>

#include <chrono>
#include <fstream>
#include <iostream>
#include <sstream>
#include <thread>

namespace Xbat {
namespace Util {

//格式："2019-07-18 12:00:00"
string CTime::GetSystemTime() {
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

int CTime::GetTimeZone(const string &time_zone_file) {
  string result;
  if (access("/etc/localtime", F_OK) != 0) {
    // Errorf("/etc/localtime not exist");
    return 40;
  }
  string cur_time_zone_path = "";
  result = Exec::Run("ls -l /etc/localtime");
  auto pos = result.rfind(" ");
  if (pos != string::npos) {
    cur_time_zone_path = result.substr(pos + 1);
  }
  YAML::Node nodeYml = YAML::LoadFile(time_zone_file);
  if (auto ndList = nodeYml["timezone"]) {
    for (auto node : ndList) {
      string path = node["path"].as<std::string>();
      if (path == cur_time_zone_path) {
        return node["id"].as<int>();
      }
    }
  }
  return 40;
}

bool CTime::SetTimeZone(const string &time_zone_file, int time_zone) {
  if (time_zone < 0) {
      return true;
  }
  //设置时区
  if (time_zone_file.size() > 0) {
    YAML::Node nodeYml = YAML::LoadFile(time_zone_file);
    if (auto ndList = nodeYml["timezone"]) {
      for (auto node : ndList) {
        int id = node["id"].as<int>();
        if (id == time_zone) {
          string timezonePath = node["path"].as<string>();
          string cmd = "ln -sf " + timezonePath + " /etc/localtime";
          Exec::Run(cmd);
          Exec::Run("hwclock -uw");
          return true;
        }
      }
    }
  }
  return false;
}

bool CTime::SetSysTime(const string &cur_time) {
  //设置系统时钟,将系统时钟同步到硬件时钟，系统重启后能够使用新的时间
  Exec::Run("date -s \"" + cur_time + "\"");
  Exec::Run("hwclock -uw");
  return true;
}

int CTime::GetSystemTimeCount() {
  chrono::time_point<chrono::system_clock, chrono::milliseconds> tp =
      chrono::time_point_cast<chrono::milliseconds>(
          chrono::system_clock::now());
  time_t timeCount = tp.time_since_epoch().count();
  return time(&timeCount);
}

int CTime::GetMillisecond() {
  struct timeval tv;
  struct timezone tz;
  gettimeofday(&tv, &tz);
  return tv.tv_sec * 1000 + tv.tv_usec / 1000;
}
//超时等待函数
void CTime::msleep(int ms) {
  std::this_thread::sleep_for(std::chrono::milliseconds(ms));
}

string CTime::TimestampToString(time_t t,int nType){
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

}  // namespace util
}  // namespace xassets