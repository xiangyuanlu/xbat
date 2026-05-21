#include "Window.h"
#include "WindowManager.h"

#include "Widget.h"
#include <linux/input.h>
#include <G3000Manager.h>
#include <chrono>
#include <spdlog/spdlog.h>

namespace display
{

namespace wm
{

static std::chrono::time_point<std::chrono::steady_clock> escPressTime;

Window::Window(WindowManager *wm, const char *name)
{
    this->wm = wm;
    this->name = (char *)name;

    for (int i = 0; i < Window::MaxWidgetNum; i++)
    {
        this->widgts[i] = nullptr;
    }
    this->widgetNum = 0;
    this->parent = nullptr;
}

void Window::AddWidget(Widget *widget)
{
    if (this->widgetNum >= Window::MaxWidgetNum)
        return;

    this->widgts[this->widgetNum] = widget;
    this->widgetNum++;
}
void Window::Show()
{
    this->wm->ShowWindow(this);
}

void Window::SetParent(Window *parent)
{
    this->parent = parent;
}

void Window::ProcessKey(int kMod, int kVal)
{
    // SPDLOG_INFO("Presskey mod:{0}  val:{1}", kMod,kVal);
    if (kMod == 0)
    { //key_up
        if (kVal == KEY_ESC)
        {
            // ESC释放时检查按压时长，超过1秒才静音继电器告警
            auto pressDuration = std::chrono::duration_cast<std::chrono::seconds>(
                std::chrono::steady_clock::now() - escPressTime).count();
            int pos = 1;
            if (pressDuration >= 1)
            {
                Xbat::G3000Manager::GetInstance().MuteRelayAlarm(pos, pressDuration);
            }
            // 记录ESC按下时间
            if (this->parent != nullptr)
            {
                this->parent->Show();
                return;
            }
        }
    }
    else if (kMod == 1)
    { //key_down
        if (kVal == KEY_ESC)
        {
            escPressTime = std::chrono::steady_clock::now();
        }
    }
    if (this->widgetNum > 0)
    {

        this->widgts[0]->ProcessKey(kMod, kVal);
    }
}
void Window::OnTimer()
{
    for (int i = 0; i < widgetNum; i++)
    {
        this->widgts[i]->OnTimer();
    }
}
void Window::OnDraw()
{
    DisplayDevice *disp = this->wm->GetDispaly();
    if (disp) disp->ClearScreen();

    for (int i = 0; i < widgetNum; i++)
    {
        this->widgts[i]->OnDraw();
    }
}

DisplayDevice *Window::GetDisplay()
{
    return this->wm->GetDispaly();
}

void Window::BackStep()
{
    for (int i = 0; i < widgetNum; i++){
        this->widgts[i]->BackStep();
    }
}

void Window::Redraw()
{
    this->wm->RedrawWindow(this);
}

} // namespace wm

} // namespace display