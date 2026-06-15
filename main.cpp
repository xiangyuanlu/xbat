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
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>
#include <cmdline.h>
#include <chrono>
#include <iostream>
#include <thread>
#include <linux/watchdog.h>

#include "Version/version.h"
#include "spdlog/sinks/rotating_file_sink.h"

#include <ConfigGlobal.h>
#include <WebAPI.h>
#include <Transfer/XbusManager.h>
#include <GroupManager.h>
#include <NorthManager.h>
#include <G3000Manager.h>
#include <AlarmManager.h>
#include "XbmUI.h"
#include <cmrc/cmrc.hpp>
// #include <db.h>
#include "XbmUIV3.h"
#include <RTestRecordManager.h>
#include <DischargeManager.h>
#include "Capacity/CapacityCheck.h"
#include <toml.hpp>

CMRC_DECLARE(misc);
using namespace std;
using namespace Xbat::Config;
int lockfd = -1;

namespace {
const int DEFAULT_LOG_LEVEL = 4;

int NormalizeLogLevel(int level, int fallback = DEFAULT_LOG_LEVEL) {
    if (level < static_cast<int>(spdlog::level::trace) ||
        level > static_cast<int>(spdlog::level::off)) {
        return fallback;
    }
    return level;
}

void ApplyLogLevel(int level) {
    auto logLevel = static_cast<spdlog::level::level_enum>(NormalizeLogLevel(level));
    spdlog::set_level(logLevel);
    spdlog::flush_on(logLevel);

    auto ulog = spdlog::get("user_op");
    if (ulog != nullptr) {
        ulog->set_level(spdlog::level::info);
        ulog->flush_on(spdlog::level::info);
    }
}

int ReadLogLevelFromGlobalToml(const std::string &path, int fallback) {
    try {
        auto table = toml::parse_file(path);
        return NormalizeLogLevel(table["log"]["level"].value_or(fallback), fallback);
    } catch (const std::exception &e) {
        SPDLOG_ERROR("reload log level failed path:{0} error:{1}", path.c_str(), e.what());
    }
    return fallback;
}

void ReloadLogLevelIfChanged(const std::string &globalTomlPath, time_t &lastModifyTime, int &currentLogLevel) {
    struct stat statbuf;
    if (stat(globalTomlPath.c_str(), &statbuf) != 0 || statbuf.st_mtime == lastModifyTime) {
        return;
    }
    lastModifyTime = statbuf.st_mtime;

    int newLogLevel = ReadLogLevelFromGlobalToml(globalTomlPath, currentLogLevel);
    if (newLogLevel == currentLogLevel) {
        return;
    }

    ApplyLogLevel(newLogLevel);
    SPDLOG_INFO("log level reload from global.toml old:{0} new:{1}", currentLogLevel, newLogLevel);
    currentLogLevel = newLogLevel;
}
}

// 写完minidump后的回调函数
static bool dumpCallback(const google_breakpad::MinidumpDescriptor& descriptor,
                         void* context, bool succeeded) {
    printf("Dump path: %s\n", descriptor.path());
    if (lockfd > 0) {
        ::close(lockfd);
    }
    return succeeded;
}

std::string CurrentDir() {
    char buffer[128];
    int i;
    int rslt = readlink("/proc/self/exe", buffer, 128);
    if (rslt < 0 || (rslt >= 128)) {
        return nullptr;
    }
    buffer[rslt] = '\0';
    for (i = rslt; i >= 0; i--) {
        if (buffer[i] == '/') {
            buffer[i + 1] = '\0';
            break;
        }
    }

    return string(buffer);
}

int watchdog() {
    char line[1024 * 10];
    // file lock
    string cur_path = CurrentDir() + ".lock/";
    if (access(cur_path.c_str(), F_OK) != 0) {
        mkdir(cur_path.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
    }
    std::string lockName = cur_path + "watchdog.lock";
    lockfd = open(lockName.c_str() , O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (-1 == lockfd) {
        fprintf(stderr, "Error opening lock file %s\n", lockName.c_str());
        return EXIT_FAILURE;
    }

    if (flock(lockfd, LOCK_EX | LOCK_NB) != 0) {
        fprintf(stderr, "Error locking file %s\n", lockName.c_str());
        ::close(lockfd);
        return EXIT_FAILURE;
    }

    ConfigGlobal& confGbl = ConfigGlobal::GetInstance();

    auto max_size = confGbl.GetLogSize();
    auto max_files = confGbl.GetLogFileNum();
    auto max_fd = confGbl.GetWtdMaxFd();
    auto logger = spdlog::rotating_logger_mt(
            "watchdog", confGbl.GetLogDir() + "/watchdog.log", max_size, max_files);
    std::string log_f = confGbl.GetLogDir() + "/watchdog.log";
    chmod(log_f.c_str(), 0640);
    spdlog::set_default_logger(logger);
    logger->set_pattern("[%m-%d %H:%M:%S.%e][%s:%#][%L] : %v");
    spdlog::set_level(static_cast<spdlog::level::level_enum>(1));
    spdlog::flush_on(static_cast<spdlog::level::level_enum>(1));

    SPDLOG_INFO("---watchdog start---");
    std::ifstream fsUptime("/proc/uptime");

    if (fsUptime.is_open()) {
        if (fsUptime.getline(line, 1024 * 2)) {
            SPDLOG_INFO("uptime:{0}", std::string(line, std::strlen(line)));
        }
        fsUptime.close();
    }
    int wtdMode = confGbl.GetWtdMode();

    int hardMode = wtdMode & 0x01;
    int fdWtd = -1;
    if (hardMode) {
        ::system("killall watchdog && sleep 1");
        fdWtd = ::open("/dev/watchdog", O_WRONLY);
        int timeout = confGbl.GetWtdPeriod();
        ioctl(fdWtd, WDIOC_SETTIMEOUT, &timeout);
    }

    pid_t appPid = -1;
    std::string appName = confGbl.GetWtdApp();
    std::string procFile;

    int secNum = 0;
    const int StatPeriod = 300;

    std::string fdSizeTxt;
    std::string vmSizeTxt;
    std::string vmRssSizeTxt;
    std::string threadsTxt;

    int prevUsage = -1;
    for (;;) {
        sleep(1);
        secNum++;

        // 回收已退出的子进程，避免 zombie 堆积。
        // 历史代码只在 /proc/<pid>/status 看到 'Z' 时把 appPid 置 -1 然后再 fork，
        // 从未 waitpid，所以 kill -9 worker 之后 zombie 会一直挂在进程表里。
        for (;;) {
            int status = 0;
            pid_t reaped = ::waitpid(-1, &status, WNOHANG);
            if (reaped <= 0) {
                break;
            }
            SPDLOG_INFO("reap child pid:{0} exit_status:{1}", reaped, status);
            if (reaped == appPid) {
                appPid = -1;
            }
        }

        if (fdWtd > 0) {
            ioctl(fdWtd, WDIOC_KEEPALIVE, 0);
        }
        if (appPid <= 0) {
            appPid = fork();
            if (appPid == 0) {
                prevUsage = -1;
                execlp(appName.c_str(), "xbat", NULL);
                break;
            } else {
                procFile = "/proc/" + std::to_string(appPid) + "/status";
                SPDLOG_INFO("fork pid:{0}", appPid);
            }
        } else {
            std::ifstream fs(procFile);
            if (fs.is_open()) {
                int state = 0;
                while (fs.getline(line, 256)) {
                    if (!memcmp(line, "State:", 6)) {
                        if (line[7] == 'Z') {
                            state = 1;
                        }
                        if (secNum < StatPeriod) {
                            break;
                        }
                    } else if (!memcmp(line, "FDSize:", 7)) {
                        fdSizeTxt = string(line, strlen(line));
                    } else if (!memcmp(line, "VmSize:", 7)) {
                        vmSizeTxt = string(line, strlen(line));
                    } else if (!memcmp(line, "VmRSS:", 6)) {
                        vmRssSizeTxt = string(line, strlen(line));
                    } else if (!memcmp(line, "Threads:", 8)) {
                        threadsTxt = string(line, strlen(line));
                    }
                }
                if (state != 0) {
                    appPid = -1;
                }
            } else {
                appPid = -1;
            }
        }

        if (secNum >= StatPeriod) {
            int fdNum = 0;
            {
                std::array<char, 128> buffer;
                std::string result;
                string command = "ls /proc/" + to_string(appPid) + "/fd | wc -l";
                std::unique_ptr<FILE, decltype(&pclose)> pipe(popen(command.c_str(), "r"), pclose);
                if (!pipe) {
                    throw std::runtime_error("popen() failed!");
                }
                while (fgets(buffer.data(), buffer.size(), pipe.get()) != nullptr) {
                    result += buffer.data();
                }
                fdNum = atoi(result.c_str());
            }
            SPDLOG_INFO("pid:{0} ,{1},fdNum  {2},{3},{4},{5}", appPid, fdSizeTxt, fdNum, vmSizeTxt, vmRssSizeTxt, threadsTxt);

            std::string procStat = "/proc/" + std::to_string(appPid) + "/stat";
            std::ifstream fsStat(procStat);
            if (fsStat.is_open()) {
                if (fsStat.getline(line, 1024 * 2)) {
                    std::istringstream iss(string(line, strlen(line)));
                    std::vector<std::string> results(
                            std::istream_iterator<std::string>{iss},
                            std::istream_iterator<std::string>());

                    auto usage =
                            std::atoi(results[13].c_str()) + std::atoi(results[14].c_str());
                    if (prevUsage > 0) {
                        int diff = usage - prevUsage;
                        auto sysTick = sysconf(_SC_CLK_TCK);

                        SPDLOG_INFO("pid:{0} ,cpu:{1:.2f}%", appPid,
                                    diff * 100.0f / sysTick / StatPeriod);
                        prevUsage = usage;
                    } else {
                        prevUsage = usage;
                    }
                }
            }

            secNum = 0;

            if (appPid > 0) {
                // 监控内存占用超出时重启（当前没有内存泄漏情况，但V3.0版本在个别现场的机器上有出现）
                auto end_pos = vmRssSizeTxt.rfind(" ");
                auto start_pos = vmRssSizeTxt.rfind(" ", end_pos-1);
                if (end_pos != string::npos && start_pos != string::npos && end_pos > start_pos) {
                    string tStr = vmRssSizeTxt.substr(start_pos+1, end_pos-start_pos);
                    int vmRssSize = atoi(tStr.c_str());
                    if (vmRssSize > 46080) {// 45m
                        SPDLOG_INFO("vmRssSize{0} > 45M, restart xbat.", vmRssSize);
                        string cmd = "kill " + to_string(appPid);
                        system(cmd.c_str());
                    }
                }

                if (fdNum > max_fd) {// 句柄过多（当前未发现该情况，但V3.0版本有，出现原因是北向modbus-tcp不停的连接断开）
                    SPDLOG_INFO("fdNum{0} > {1}, restart xbat.", fdNum, max_fd);
                    string cmd = "kill " + to_string(appPid);
                    system(cmd.c_str());
                }
            }
        }
    }

    return -1;
}

int ReplaceScript() {
    // system(string("sudo chmod -R 757 /etc/init.d").c_str()); //install use root
    string dstPath = "/etc/init.d/S45app";
    string srcPath = "misc/S45app";
    if(0 == access("/proc/net/can",F_OK)){
        if(0 == access(dstPath.c_str(),F_OK)){
            remove(dstPath.c_str());
        }
        dstPath = "/etc/init.d/S46app";
        srcPath = "misc/S46app";
    }

    if (access(dstPath.c_str(), F_OK) == 0) {
        remove(dstPath.c_str());
    }

    auto fs = cmrc::misc::get_filesystem();
    auto cfgMisc = fs.open(srcPath.c_str());
    int fd = open(dstPath.c_str(), O_RDWR | O_CREAT | O_TRUNC, 0755);
    if (fd >= 0) {
        write(fd, cfgMisc.cbegin(), cfgMisc.size());
        ::close(fd);
        // system(string("chmod 755 " + dstPath).c_str());
        cout << "Set " << dstPath << " success." << endl;
    } else {
        cout << "Write " << dstPath << " fail." << endl;
    }

    // system("sudo chmod a+x /etc/init.d/S45app"); //修改源文件权限即可
    // system("sudo find /etc/ -name *.conf | xargs chmod 640");
    // system("sudo chmod 660 /dev/watchdog");     //配置udev
    // system("sudo setcap CAP_NET_BIND_SERVICE=+eip /xbrother/app/xbat/xbat");    //move to start
    // system("sudo chown -R xbrother /dev/fb0");       xbrother添加到vedio和input组
    // system("sudo chown -R xbrother /dev/input");
    // system("sudo chown -R xbrother /dev/ttyS1 /dev/ttyS2 /dev/ttyS3 /dev/ttyS4");    //dailout组有ttyS的操作权限
    return 0;
}

int main(int argc, char** argv) {
    cmdline::parser p;

    p.add("version", 'v', "show version");
    p.add("script", 's', "replace script");
    p.add("git", 'g', "show git info");
    p.add("watchdog", 'w', "wathdog mode");
    p.add("uninstall", 'u', "uninstall xbat");
    p.add("upgrade", 'p', "upgrade xbat");
    p.add("oldVersion", 'f', "old version update");

    p.parse_check(argc, argv);
    if (p.exist("version")) {
        cout << tag_name << endl;
        return 0;
    }

    if (p.exist("script")) {//替换脚本
        ReplaceScript();
        return 0;
    }

    if (p.exist("oldVersion")) {//旧版本升级，替换脚本,读取数据库文件，将配置还原
        ReplaceScript();
        remove("/usr/bin/xbm.sh");
        // ReadDbToToml();
        system("sync");
        system("reboot");
        return 0;
    }

    if (p.exist("git")) {
        cout << branch_name << ":" << commit_hash << ":" << tag_name << endl;
        return 0;
    }

    if (p.exist("uninstall")) {
        if(0 != access("/proc/net/can",F_OK)){
            remove("/etc/init.d/S45app");
        }else{
            remove("/etc/init.d/S46app");
        }
        remove("/xbrother/data/log");
        remove("/xbrother/app/xbat");
        cout << "uninstall success, reboot!" << endl;
        system("reboot");
        return 0;
    }

    if (p.exist("upgrade")) {
        if (!SystemUpdate()) {
            cout << "upgrade failed." << endl;
        } else {
            cout << "upgrade success, reboot!" << endl;
        }
        return 0;
    }

    if (p.exist("watchdog")) {
        return watchdog();
    }

    // file lock
    string cur_path = CurrentDir() + ".lock/";
    if (access(cur_path.c_str(), F_OK) != 0) {
        mkdir(cur_path.c_str(), S_IRWXU | S_IRWXG | S_IRWXO);
        chmod(cur_path.c_str(), 0750);
    }
    std::string xb_lk = cur_path + "xbat.lock";
    lockfd = open(xb_lk.c_str() , O_WRONLY | O_CREAT | O_TRUNC, 0666);
    if (-1 == lockfd) {
        fprintf(stderr, "Error opening lock file %s\n", xb_lk.c_str());
        return EXIT_FAILURE;
    }

    if (flock(lockfd, LOCK_EX | LOCK_NB) != 0) {
        fprintf(stderr, "Error locking file %s\n", xb_lk.c_str());
        ::close(lockfd);
        return EXIT_FAILURE;
    }

    ConfigGlobal& confGbl = ConfigGlobal::GetInstance();
    std::string dumpDir = confGbl.GetDumpPath();
    system(("mkdir -p " + dumpDir).c_str());
    // 初始化ExceptionHandler
    google_breakpad::MinidumpDescriptor descriptor( dumpDir);  // minidump文件写入到的目录
    google_breakpad::ExceptionHandler eh(descriptor, NULL, dumpCallback, NULL, true, -1);
// return 0;

    auto logger = spdlog::rotating_logger_mt( "xbat", confGbl.GetLogDir() + "/xbat.log",
                                              confGbl.GetLogSize(), confGbl.GetLogFileNum());
    chmod((confGbl.GetLogDir()).c_str(), S_IRWXU | S_IRGRP | S_IXGRP);
    spdlog::set_default_logger(logger);
    logger->set_pattern("[%m-%d %H:%M:%S.%e][%t][%s:%#][%L] : %v");

    auto log_level = confGbl.GetLogLevel();

    auto oplog = spdlog::rotating_logger_mt(
            "user_op", confGbl.GetLogDir() + "/user_op.log", confGbl.GetLogSize(), 3);
    oplog->set_pattern("[%m-%d %H:%M:%S.%e][%t][%s:%#][%L] : %v");
    oplog->set_level(static_cast<spdlog::level::level_enum>(2));
    oplog->flush_on(static_cast<spdlog::level::level_enum>(2));
    ApplyLogLevel(log_level);

    std::string globalTomlPath = CurrentDir() + "/Config/global.toml";
    time_t lastLogConfigModifyTime = 0;
    struct stat logConfigStat;
    if (stat(globalTomlPath.c_str(), &logConfigStat) == 0) {
        lastLogConfigModifyTime = logConfigStat.st_mtime;
    }
    int currentLogLevel = NormalizeLogLevel(log_level);

    SPDLOG_INFO("system start");
    // system("sudo setcap CAP_NET_BIND_SERVICE=+eip /xbrother/app/xbat/xbat");    //enable first
    if(0 == access("/proc/net/can",F_OK)){
        SPDLOG_INFO("proc/net/can access ok");
        system("sudo find /etc/ -name \"*.conf\" | xargs sudo chmod 640");   //for hw encryption
        system("sudo chmod 660 /dev/watchdog");
    }else{
        SPDLOG_INFO("proc/net/can access failed");
        system("find /etc/ -name \"*.conf\" | xargs chmod 640");   //for hw encryptio
        system("chmod 660 /dev/watchdog");
    }


    Xbat::AlarmManager::GetInstance();
    XbusManager::GetInstance();
    Xbat::GroupManager::GetInstance();
    Xbat::G3000Manager::GetInstance();
    Xbat::DischargeManager::GetInstance();
    Xbat::RTestRecordManager::GetInstance();

    Xbat::XNorth::NorthManager::GetInstance();
    Xbat::Web::WebAPI::GetInstance();
    // Xbat::Capacity::CapacityCheck::GetInstance().DevDetect();
    if(0 == access("/proc/net/can",F_OK)){
        Xbat::Capacity::CapacityCheck::GetInstance();
        XbmUIV3 *ui = new XbmUIV3();
        ui->Run();
    }
    else{
        XbmUI *ui = new XbmUI();
        ui->Run();
    }
    for (;;) {
        ReloadLogLevelIfChanged(globalTomlPath, lastLogConfigModifyTime, currentLogLevel);
        std::this_thread::sleep_for(std::chrono::seconds(10));
    }
    // return 0;
}
