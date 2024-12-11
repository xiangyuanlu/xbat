

#include "DataGridV2.h"

#include "../Window.h"
#include "../EventHandler.h"

#include <linux/input.h>

#include <spdlog/spdlog.h>
#include<algorithm>
namespace display
{
namespace wm
{

namespace widget
{

DataGridV2::DataGridV2(Window *w, int x, int y, int width, int height, bool showArrow,int dimension, std::function<std::string(char,int,int)> getter)
{
    this->win = w;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
    this->showArrow = showArrow;
    this->getter = getter;
    this->itemNum = 0;
    this->dimen = dimension;
}

int DataGridV2::AddItem(std::vector<std::string>& val, std::vector<int>& pos)
{
    if (val.size() != pos.size()){
        SPDLOG_ERROR("DataGridV2::AddItem failed value_size:{0}  pos_size:{1}", val.size(), pos.size());
        return -1;
    }
    items.push_back(val);
    poses.push_back(pos);
    return 0;
}

void DataGridV2::SetPos(int x,int y){
    this->xNum = x;
    this->yNum = y;
}

void DataGridV2::SetMaxXY(int mx,int my){
    this->xMax = mx;
    this->yMax = my;
}

void DataGridV2::SetMod(char m){
    this->mod = m;
}

void DataGridV2::Reset(){
    xNum = 0;
    yNum = 0;
    mod = 'x';
}

void DataGridV2::ClearItems()
{
    items.clear();
    poses.clear();
}

void DataGridV2::OnDraw()
{
    SPDLOG_TRACE("---------on draw mod:{0} x:{1} y:{2}", mod,xNum,yNum);
    //x代表不同类的数据,y代表同类数据.
    this->getter(this->mod, this->xNum, this->yNum);
    DisplayDevice *disp = this->win->GetDisplay();
    disp->SetBrush(0, 0);
    disp->FillRectangle(x,y, width, height);
    disp->SetPen(0, 1);


    int y_count = items.size();
    if(0 == y_count){
        SPDLOG_ERROR("items count is 0");
        return;
    }
    int y_step = 32 / y_count;
    int y_pos = 0;
    for(auto i = 0; i < y_count; i++){  //draw line by line
        auto line_items = items[i];
        auto line_pos = poses[i];
        int x_count = line_items.size();
        for(auto j = 0; j < x_count; j++){
            SPDLOG_TRACE("------ draw str:{0} length:{1}  x:{2} y:{3}", line_items[j], line_items[j].length(), line_pos[j], y_pos);
            disp->DrawText(line_items[j].c_str(), line_pos[j], y_pos, line_items[j].length() * 8);
        }
        y_pos += y_step;
    }
}

void DataGridV2::ProcessKey(int kMod, int keyVal)
{    
    SPDLOG_TRACE("------1 DataGrid ProcessKey, kmod:{0} val:{1} mod:{2} xM:{3} x:{4} yM:{5} y:{6}", kMod, keyVal, this->mod, xMax,xNum,yMax,yNum);

    if (1 == kMod)
    { //1 == key_down  up+ down-
        switch (keyVal)
        {
        case KEY_UP:
            if('x' == this->mod){
                this->xNum += 1;
                if(-1 != this->xMax && xNum >= xMax){
                    this->xNum -=1;
                }
                this->win->Redraw();
            }else if('y' == this->mod){
                this->yNum += 1;
                if(-1 != this->yMax && yNum >= yMax){
                    this->yNum -=1;
                }
                this->win->Redraw();
            }
            //only redraw if new data
            break;
        case KEY_DOWN:
            if('x' == this->mod){
                this->xNum -= 1;
                if(xNum < 0){
                    xNum = 0;
                }
                this->win->Redraw();
            }else if('y' == this->mod){
                this->yNum -= 1;
                if(yNum < 0){
                    yNum = 0;
                }
                this->win->Redraw();
            }
            //only redraw if new data
            break;
        case KEY_ENTER:
            if(2 == dimen){
                if('x' == this->mod){
                    this->mod = 'y';
                    this->win->Redraw();
                }else if('y' == this->mod){
                    this->mod = 'x';
                    this->win->Redraw();
                }
            }
            break;
        default:
            break;
        }
    }
}

} // namespace widget
} // namespace wm
} // namespace display