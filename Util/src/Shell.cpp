#include "Shell.h"

#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <iostream>
#include <vector>
#include <UtilString.h>

using namespace std;


namespace Xbat {
namespace Util {

void Shell::ExecCmdWithoutResult(const string &cmd) { system(cmd.c_str()); }

bool Shell::ExecCmdWithResultOriginal(const string &cmd, string &result) {
  FILE *stream = NULL;
  stream = popen(cmd.c_str(), "r");  //以只读方式打开
  if (stream == NULL) {              //判断是否打开失败
    return false;
  }

  char buffer[1024] = {0};
  while (fgets(buffer, sizeof(buffer), stream) != NULL) {  //循环读取
    result += buffer;
    memset(buffer, 0, sizeof(buffer));
  }

  pclose(stream);
  return true;
}

//输出结果去掉\n，适合于命令执行结果只有单行
bool Shell::ExecCmdWithResultNoEndl(const string &cmd, string &result) {
  FILE *stream = NULL;
  stream = popen(cmd.c_str(), "r");  //以只读方式打开
  if (stream == NULL) {              //判断是否打开失败
    return false;
  }

  char buffer[1024];
  memset(buffer, 0, sizeof(buffer));
  while (fgets(buffer, sizeof(buffer), stream) != NULL) {  //循环读取
    if (buffer[strlen(buffer) - 1] == '\n') {
      buffer[strlen(buffer) - 1] = '\0';
    }
    result += buffer;
    memset(buffer, 0, sizeof(buffer));
  }

  pclose(stream);
  return true;
}

void Shell::KillProcessWithPatten(const string &patten) {
  string cmd = "ps -ef | grep " + patten +
               " | grep -v grep | awk '{print $1}' | xargs kill -9";
  system(cmd.c_str());
}

/*1. ps -ef | grep patten
 * 2. 找到进程号，kill -9 xxx
 * */
bool Shell::IsArm() {
  string result;
  ExecCmdWithResultNoEndl("arch", result);
  if (result.find("arm") != string::npos) {
    return true;
  }
  return false;
}

bool Shell::ProcessExist(const string &process) {
  string result;
  string cmd = "ps -ef | grep " + process + " | grep -v \"grep\"";
  ExecCmdWithResultOriginal(cmd, result);
  if (result.size() > 0) {
    return true;
  }
  return false;
}

int Shell::ProcessId(const string &process) {
  string result;
  string cmd = "ps -ef | grep " + process + " | grep -v \"grep\"";
  ExecCmdWithResultOriginal(cmd, result);
  if (result.size() > 0) {
    vector<string> s = UtilString::splitString(result, " ");
    if (s.size() == 0) {
      return -1;
    }
    int id = UtilString::DecStringToInt(s[0]);
    if (id == 0) {
      id = UtilString::DecStringToInt(s[1]);
    }

    return id;
  }
  return -1;
}

}
}