
#ifndef __LISTAUTOSCROLL_H__
#define __LISTAUTOSCROLL_H__

#include "../Widget.h"

namespace display
{

namespace wm
{

namespace widget
{

class ListAutoScroll : public Widget
{
private:
    static const int MaxItemNum = 256;
    int ItemWidth=128/2;
    bool showArrow;

    char *itemsHeader[MaxItemNum];
    char *itemsValue[MaxItemNum];
    int itemNum;

    bool scrollStop;
    int tickNum = 0;
   

    int drawOffset=0;

protected:
    void OnDraw();
    void OnTimer();
    void ProcessKey(int kMod, int keyVal);

public:
    ListAutoScroll(Window *w, int x, int y, int width, int height);

    int AddItem(const char *itemHeader,const char * itemValue);
    void ClearItems();
    void SetItemWidth(int width);
    void StartScroll();
};
} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display

#endif