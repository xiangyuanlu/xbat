

#ifndef __WIDGET_H__
#define __WIDGET_H__

namespace display
{

namespace wm
{

class Window;
class EventHandler;

class Widget
{
protected:
    int x, y, width, height;
    bool focused;
    Window *win;
    EventHandler *eventHandler = nullptr;

protected:
    friend class Window;
    virtual void OnDraw() = 0;
    virtual void OnTimer();
    virtual void ProcessKey(int kMod, int keyVal) = 0;
    virtual void BackStep();

public:
    void SetFocus(bool state);
    bool IsFocused();

    void AddEventHandler(EventHandler *handler);
};
// namespace widget

} // namespace wm

// namespace wm
} // namespace display

#endif