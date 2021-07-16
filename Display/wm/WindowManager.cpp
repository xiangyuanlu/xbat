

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

using namespace display::hw;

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