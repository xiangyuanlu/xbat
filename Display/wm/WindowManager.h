

#ifndef __WINDOW_MANAGER_H__
#define __WINDOW_MANAGER_H__
#include <iostream>
#include <thread>
#include <chrono>
#include <mutex>

#include <stdio.h>

#include "../hw/DisplayDevice.h"

using namespace std;
using namespace display::hw;

namespace display
{
namespace wm
{
class Window;

class WindowManager
{
public:
    static WindowManager *GetInstance();

public:
    WindowManager();
    void Run();

    DisplayDevice *GetDispaly();
    Window *CreateWindow(const char *name);

    void ShowWindow(Window *w);
    void RedrawWindow(Window *w);

private:
    static WindowManager *singleton;
    static mutex mtx;
    void messageLoop();
    void timerLoop();
    static const int MaxWindowNum = 50;
    Window *windows[MaxWindowNum];
    Window *curWindow;
    int windowsNum;
    DisplayDevice *dispDev = nullptr;
    std::thread msgLoopThread;
    std::thread tmrLoopThread;
};

} // namespace wm
} // namespace display

#endif