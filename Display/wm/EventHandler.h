
#ifndef __EVENT__HANDLER__
#define __EVENT__HANDLER__

namespace display
{

namespace wm
{

class Widget;

class EventHandler
{
public:
    virtual void OnItemSelected(Widget *w, int index) = 0;
    virtual void OnInputFinished(Widget *w, char *txt) = 0;
};
} // namespace wm
} // namespace display

#endif