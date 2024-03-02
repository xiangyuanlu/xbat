
#ifndef __IPEDIT_V3_H__
#define __IPEDIT_V3_H__

#include "../Widget.h"

namespace display
{

namespace wm
{

namespace widget
{

class IPEditV3 : public Widget
{
private:
    char ip[16];
    bool showCaret = false;
    int caretIndex = 0;
    int tickNum = 0;
    // int curNum = 0;      //上下翻时,当前的数字.

protected:
    void OnDraw();
    void OnTimer();
    void ProcessKey(int kMod, int keyVal);

public:
    IPEditV3(Window *w, int x, int y, int width, int height);

public:
    void SetIP(const char *ip);
};

} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display

#endif