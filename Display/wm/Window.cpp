#include "Window.h"
#include "WindowManager.h"

#include "Widget.h"
#include <linux/input.h>

namespace display
{

namespace wm
{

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
    if (kMod == 0)
    { //key_down

        if (kVal == KEY_ESC)
        {
            if (this->parent != nullptr)
            {
                this->parent->Show();
                return;
            }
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