

#ifndef __LABEL_H__
#define __LABEL_H__

#include "../Widget.h"

namespace display
{

namespace wm
{

namespace widget
{
class Label : public Widget
{
private:
    char text[32];

protected:
    void OnDraw();
    void ProcessKey(int kMod, int keyVal);

public:
    Label(Window *w, int x, int y, int width, int height);

    void SetText(const char *txt);
    void ClearText();
};
} // namespace widget
} // namespace wm
} // namespace display

#endif