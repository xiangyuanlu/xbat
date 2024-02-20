
#ifndef __DATAGRID_H__
#define __DATAGRID_H__
#include <functional>

#include "../Widget.h"

namespace display
{

namespace wm
{

namespace widget
{
//参考添加测点的函数,来写获取值的回调函数.
class DataGrid : public Widget
{
private:
    char mod = 'x';
    int groupNun;
    int batNum; 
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
// std::function<int(std::string)> setter
//group bat field(v t r)
// std::function<std::string(int,int,char)> getter
    DataGrid(Window *w, int x, int y, int width, int height, bool showArrow,std::function<std::string(int,int,char)> getter);
    int AddItem(char *item);
    void SetItem(int index, char *item);
};
} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display

#endif