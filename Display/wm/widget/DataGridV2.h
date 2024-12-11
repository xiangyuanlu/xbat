
#ifndef __DATAGRIDV2_H__
#define __DATAGRIDV2_H__
#include <functional>

#include "../Widget.h"
#include <vector>
#include <string>

namespace display
{

namespace wm
{

namespace widget
{
//参考添加测点的函数,来写获取值的回调函数.
class DataGridV2 : public Widget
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

    std::vector<std::vector< std::string>> items;
    std::vector<std::vector<int>> poses;

    int itemNum = 0;

    int dispItemNum;

protected:
    void OnDraw();
    void ProcessKey(int kMod, int keyVal);

public:
// std::function<int(std::string)> setter
//group bat field(v t r)
// std::function<std::string(int,int,char)> getter
    DataGridV2(Window *w, int x, int y, int width, int height, bool showArrow, int dimension  ,std::function<std::string(char,int,int)> getter);
    int AddItem(std::vector<std::string>& val, std::vector<int>& pos);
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