#pragma once
/*shell.h
 * description: 用于系统命令的交互，执行系统命令，获取系统结果
 * * */
#include <string>
using namespace std;
namespace Xbat {
namespace Util {

class Shell {
 public:
  //不带有结果
  static void ExecCmdWithoutResult(const string &cmd);
  //带有完整的结果
  static bool ExecCmdWithResultOriginal(const string &cmd, string &result);
  //将结果去掉换行符
  static bool ExecCmdWithResultNoEndl(const string &cmd, string &result);
  static void KillProcessWithPatten(const string &patten);
  static bool ProcessExist(const string &process);
  static int ProcessId(const string &process);
  static bool IsArm();
};

}
}