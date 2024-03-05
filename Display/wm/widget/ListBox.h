
#ifndef __LISTBOX_H__
#define __LISTBOX_H__

#include "../Widget.h"

namespace display
{

namespace wm
{

namespace widget
{

class ListBox : public Widget
{
private:
    static const int MaxItemNum = 1024;
    bool showArrow;

    char *items[MaxItemNum];

    int itemNum;

    int dispItemNum;
    int dispIndex;
    int selectIndex;

protected:
    void OnDraw();
    void ProcessKey(int kMod, int keyVal);

public:
    ListBox(Window *w, int x, int y, int width, int height, bool showArrow);

    int AddItem(char *item);
    void SetItem(int index, char *item);
    void SetSelectIndex(int index);
    int GetSelectIndex();
};
} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display

#endif