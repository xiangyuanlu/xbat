#include <stdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <string.h>
#include <linux/input.h>

#include "WindowManager.h"
#include "Window.h"
#include "FBDevice.h"
#include <AlarmManager.h>
#include <ConfigSystem.h>
#include <ConfigGlobal.h>
using namespace display::hw;
using namespace Xbat;
using namespace Xbat::Config;
namespace display
{
namespace wm
{

WindowManager *WindowManager::singleton = nullptr;
mutex WindowManager::mtx;

WindowManager *WindowManager::GetInstance()
{
    WindowManager::mtx.lock();
    if (WindowManager::singleton == nullptr)
    {
        WindowManager::singleton = new WindowManager();
    }
    WindowManager::mtx.unlock();
    return WindowManager::singleton;
}

WindowManager::WindowManager()
{
    for (int i = 0; i < WindowManager::MaxWindowNum; i++)
    {
        this->windows[i] = nullptr;
    }
    this->curWindow = nullptr;
    FBDevice *fb = new FBDevice();
    if (fb->Open("/dev/fb0") == 0)
    {
        this->dispDev = fb;
    }
    this->windowsNum = 0;
}

void WindowManager::timerLoop()
{

    struct timeval tv;
    while (true)
    {
        tv.tv_sec = 0; // 定时0.1秒
        tv.tv_usec = 100000;
        switch (select(0, NULL, NULL, NULL, &tv))
        {
        case -1: // 错误
            printf("Timer Error!\n");
            break;
        case 0: //超时
            break;
        default:
            break;
        }

        if (this->curWindow != nullptr)
        {
            this->curWindow->OnTimer();
        }
    }
}
void WindowManager::messageLoop()
{
    struct input_event ev;

    int fd = open("/dev/input/event0", O_RDONLY);
    if (fd < 0)
    {
        return;
    }

    bool isSetAlarmLigth;
    int isReboot = false;
    while (true)
    {
        memset(&ev, 0, sizeof(struct input_event));

        int ret = read(fd, &ev, sizeof(struct input_event));
        if (ret != sizeof(struct input_event))
        {
            printf("read error, ret: %d\n", ret);
            break;
        }
        if (ev.type == EV_KEY)
        {
            if (this->curWindow != nullptr)
            {
                this->curWindow->ProcessKey(ev.value, ev.code);
            }
            if (ev.code == KEY_1 || ev.code == KEY_0) {//长按1 关闭告警灯  //长按0 打开告警灯
                if (ev.value) {
                    isSetAlarmLigth = true;
                    auto rebootHandle = [&](int status) {
                        int count = 0;
                        while (isSetAlarmLigth) {
                            if (count < 3000) {
                                count += 10;
                                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                                continue;
                            }
                            AlarmManager::GetInstance().SetAlarmSensorLigth(status);
                        }
                    };
                    int s = ev.code == KEY_0 ? 1 : 0;
                    std::thread rbThread(rebootHandle, s);
                    rbThread.detach();
                } else {
                    isSetAlarmLigth = false;
                }
            }

            // 重置网关
            if (ev.code == 57) {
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

                            string curPath = "/xbrother/app/xbat";
                            char *buf = getcwd(NULL, 0);
                            if (buf != NULL) {
                                cout<<buf<<endl;
                                delete []buf;
                            }

                            string curDir = ConfigSystem::GetInstance().CurrentDir();
                            string filePath = curDir + "/Config";
                            system(string("rm -rf " + filePath).c_str());
//                            if (remove(filePath.c_str()) != 0) {
//
//                            }

                            filePath = ConfigSystem::GetInstance().GetAlarmFilePath();
                            system(string("rm -rf " + filePath).c_str());
//                            if (remove(filePath.c_str()) != 0) {
//
//                            }

                            //删除历史数据
                            filePath = ConfigSystem::GetInstance().GetHistoryFilePath();
                            system(string("rm -rf " + filePath).c_str());
//                            if (remove(filePath.c_str()) != 0) {
//
//                            }

                            filePath = ConfigGlobal::GetInstance().GetGroupParamFilePath();
                            system(string("rm -rf " + filePath).c_str());
//                            if (remove(filePath.c_str()) != 0) {
//
//                            }

                            string content = "# interface file auto-generated by buildroot\n\nauto lo\niface lo inet loopback\n\n";
                            content += "auto eth0\niface eth0 inet static\n";
                            content += "address 192.168.5.249\n";
                            content += "netmask 255.255.255.0\n";
                            content += "gateway 192.168.5.1\n";
                            string cmd = "echo \"" + content + "\" > /etc/network/interfaces";
                            system(cmd.c_str());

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
    }
}

void WindowManager::Run()
{
    this->msgLoopThread = std::thread(&WindowManager::messageLoop, this);
    this->tmrLoopThread = std::thread(&WindowManager::timerLoop, this);
}

Window *WindowManager::CreateWindow(const char *name)
{

    if (this->windowsNum >= WindowManager::MaxWindowNum)
        return nullptr;
    Window *w = new Window(this, name);
    this->windows[this->windowsNum] = w;
    this->windowsNum++;
    return w;
}
DisplayDevice *WindowManager::GetDispaly()
{
    return this->dispDev;
}
void WindowManager::ShowWindow(Window *w)
{
    this->curWindow = w;
    w->OnDraw();
    if (this->dispDev) {
        this->dispDev->Flush();
    }
}
void WindowManager::RedrawWindow(Window *w)
{
    if (curWindow == w)
    {
        w->OnDraw();
        if (this->dispDev) {
            this->dispDev->Flush();
        }
    }
}

} // namespace wm
} // namespace display