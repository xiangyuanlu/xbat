

#include "Widget.h"

namespace display
{

namespace wm
{

void Widget::OnTimer()
{
}
void Widget::SetFocus(bool state)
{
    this->focused = state;
}

bool Widget::IsFocused()
{
    return this->focused;
}

void Widget::AddEventHandler(EventHandler *handler)
{
    this->eventHandler = handler;
}

// namespace widget
} // namespace wm
} // namespace display