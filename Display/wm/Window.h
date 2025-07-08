

#ifndef __WINDOW_H__
#define __WINDOW_H__

#include "../hw/DisplayDevice.h"

namespace display
{
namespace wm
{

class WindowManager;

class Widget;
using namespace display::hw;

class Window
{

public:
    Window(WindowManager *wm, const char *name);

public:
    void AddWidget(Widget *widget);

    void Show();

    void SetParent(Window *parent);

    virtual void ProcessKey(int kMod, int kVal);
    virtual void OnTimer();
    virtual void OnDraw();

    void Redraw();

    DisplayDevice *GetDisplay();

    virtual void BackStep();
private:
    static const int MaxWidgetNum = 5;
    WindowManager *wm;
    Widget *widgts[MaxWidgetNum];
    int widgetNum;
    char *name;

    Window *parent;
};

} // namespace wm

} // namespace display

#endif