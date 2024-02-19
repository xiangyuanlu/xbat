
#ifndef __LISTBOX_H__
#define __LISTBOX_H__

#include "../Widget.h"

namespace display
{

namespace wm
{

namespace widget
{

class DataGrid : public Widget
{
private:
    static const int MaxX = 1024;
    static const int MaxY = 16;

    bool showArrow;

    char *items[MaxX][MaxY];

    int itemNum;

    int dispItemNum;
    int dispIndex;
    int selectIndex;

protected:
    void OnDraw();
    void ProcessKey(int kMod, int keyVal);

public:
    DataGrid(Window *w, int x, int y, int width, int height, bool showArrow);

    int AddItem(char *item);
    void SetItem(int index, char *item);
};
} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display

#endif