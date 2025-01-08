
#ifndef __DATAGRID_H__
#define __DATAGRID_H__
#include <functional>

#include "../Widget.h"
#include <string>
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
    //
    char mod = 'x';
    //general,use xNum yNum but group bat
    int xNum = 0;
    int yNum = 0;
    std::function<std::string(char,int,int)> getter;
    int dimen = 1;  //维度, 1 2
    static const int MaxItemNum = 256;
    // -1 invalid val
    int xMax = -1;
    int yMax = -1;
    bool showArrow;

    char *itemsHeader[MaxItemNum];
    char *itemsValue[MaxItemNum];
    int   itemXPos[MaxItemNum];

    int itemNum = 0;

    int dispItemNum;

protected:
    void OnDraw();
    void ProcessKey(int kMod, int keyVal);

public:
// std::function<int(std::string)> setter
//group bat field(v t r)
// std::function<std::string(int,int,char)> getter
    DataGrid(Window *w, int x, int y, int width, int height, bool showArrow, int dimension  ,std::function<std::string(char,int,int)> getter);
    int AddItem(const char *header,const char * value, int pos  = -1);
    void SetPos(int x,int y);
    void SetMod(char m);
    void ClearItems();
    void SetMaxXY(int mx,int my);
    void Reset();
};
} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display

#endif