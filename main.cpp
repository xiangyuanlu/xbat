//
// Created by wuzhixi on 2021/6/2.
//

//初始化配置模块->初始化日志模块->初始化告警模块->初始化组管理模块->初始化Xbm管理模块->初始化web模块
//->初始化LCD模块->初始化北向模块

#include <breakpad/client/linux/handler/exception_handler.h>
#include <fcntl.h>
#include <getopt.h>
#include <linux/input.h>
#include <spdlog/spdlog.h>
#include <stdlib.h>
#include <string.h>
#include <sys/file.h>
#include <unistd.h>
#include <cmdline.h>
#include <iostream>
#include <thread>

#include "Version/version.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <ConfigGlobal.h>
#include <WebAPI.h>
#include <Transfer/XbusManager.h>
#include <GroupManager.h>
#include <NorthManager.h>
#include <G3000Manager.h>
#include "XbmUI.h"
#include <cmrc/cmrc.hpp>

CMRC_DECLARE(misc);
using namespace std;
using namespace Xbat::Config;
int lockfd = -1;
// 写完minidump后的回调函数
static bool dumpCallback(const google_breakpad::MinidumpDescriptor& descriptor,
                         void* context, bool succeeded) {
    printf("Dump path: %s\n", descriptor.path());
    if (lockfd > 0) {
        ::close(lockfd);
    }
    return succeeded;
}


void recovery() {
  struct input_event ev;
  int fd = open("/dev/input/event0", O_RDONLY);
  if (fd < 0) {
    return;
  }
  int isReboot = false;
  while (true) {
    memset(&ev, 0, sizeof(struct input_event));
    int ret = read(fd, &ev, sizeof(struct input_event));
    if (ret != sizeof(struct input_event)) {
      break;
    }

    if (ev.type != EV_KEY || ev.code != 57) {
      continue;
    }
    if (ev.value) {
      isReboot = true;
      auto rebootHandle = [&]() {
        int count = 0;
        while (isReboot) {
          if (count < 5000) {
            count += 10;
            std::this_thread::sleep_for(std::chrono::milliseconds(10));
            continue;
          }
//                    Exec::Run("rm -rf /xbrother/app/config");
//                    Network::ResetNetWork();
          system("reboot");
        }
      };
      std::thread rbThread(rebootHandle);
      rbThread.detach();
    } else {
      isReboot = false;
    }
  }
}


int main(int argc, char** argv) {
    cmdline::parser p;

    p.add("version", 'v', "show version");
    p.add("script", 's', "replace script");
    p.add("git", 'g', "show git info");

    p.parse_check(argc, argv);
    if (p.exist("version")) {
        cout << tag_name << endl;
        return 0;
    }

    if (p.exist("script")) {//替换脚本
        auto checkFile = [&](const string &srcPath, const string &dstPath, bool del) {
            if (del && access(dstPath.c_str(), F_OK) == 0) {
                system(string("rm -rf " + dstPath).c_str());
            }

            auto fs = cmrc::misc::get_filesystem();
            auto cfgMisc = fs.open(srcPath.c_str());
            int fd = open(dstPath.c_str(), O_RDWR | O_CREAT, 0660);
            if (fd >= 0) {
                int r = write(fd, cfgMisc.cbegin(), cfgMisc.size());
                ::close(fd);
            }
            system(string("chmod +x " + dstPath).c_str());

        };

        checkFile("misc/S45app", "/etc/init.d/S45app", false);
        checkFile("misc/xbm.sh", "/usr/bin/xbm.sh", true);
        return 0;
    }

    if (p.exist("git")) {
        cout << branch_name << ":" << commit_hash << ":" << tag_name << endl;
        return 0;
    }

    ConfigGlobal& confGbl = ConfigGlobal::GetInstance();
    std::string dumpDir = confGbl.GetDumpPath();
    system(("mkdir -p " + dumpDir).c_str());

    // 初始化ExceptionHandler
    google_breakpad::MinidumpDescriptor descriptor( dumpDir);  // minidump文件写入到的目录
    google_breakpad::ExceptionHandler eh(descriptor, NULL, dumpCallback, NULL, true, -1);

    auto logger = spdlog::rotating_logger_mt( "xbat", confGbl.GetLogDir() + "/xbat.log",
                                              confGbl.GetLogSize(), confGbl.GetLogFileNum());
    spdlog::set_default_logger(logger);
    logger->set_pattern("[%m-%d %H:%M:%S.%e][%t][%s:%#][%L] : %v");

    auto log_level = confGbl.GetLogLevel();
    spdlog::set_level(static_cast<spdlog::level::level_enum>(log_level));
    spdlog::flush_on(static_cast<spdlog::level::level_enum>(log_level));

    auto oplog = spdlog::rotating_logger_mt(
            "user_op", confGbl.GetLogDir() + "/user_op.log", confGbl.GetLogSize(), 3);
    oplog->set_pattern("[%m-%d %H:%M:%S.%e][%t][%s:%#][%L] : %v");
    oplog->set_level(static_cast<spdlog::level::level_enum>(2));
    oplog->flush_on(static_cast<spdlog::level::level_enum>(2));

    SPDLOG_ERROR("system start");

    XbusManager::GetInstance();
    Xbat::GroupManager::GetInstance();
    Xbat::G3000Manager::GetInstance();

    Xbat::XNorth::NorthManager::GetInstance();
    Xbat::Web::WebAPI::GetInstance();

    XbmUI *ui = new XbmUI();
    ui->Run();

    for (;;) {
        std::this_thread::sleep_for(std::chrono::seconds(1));
    }
    return 0;
}



