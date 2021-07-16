
#ifndef __IPEDIT_H__
#define __IPEDIT_H__

#include "../Widget.h"

namespace display
{

namespace wm
{

namespace widget
{

class IPEdit : public Widget
{
private:
    char ip[16];
    bool showCaret = false;
    int caretIndex = 0;
    int tickNum = 0;

protected:
    void OnDraw();
    void OnTimer();
    void ProcessKey(int kMod, int keyVal);

public:
    IPEdit(Window *w, int x, int y, int width, int height);

public:
    void SetIP(const char *ip);
};

} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display

#endif