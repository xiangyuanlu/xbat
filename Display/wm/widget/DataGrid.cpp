

#include "DataGrid.h"

#include "../Window.h"
#include "../EventHandler.h"

#include <linux/input.h>

#include <string.h>
#include <spdlog/spdlog.h>
#include<algorithm>
namespace display
{
namespace wm
{

namespace widget
{

DataGrid::DataGrid(Window *w, int x, int y, int width, int height, bool showArrow,int dimension, std::function<std::string(char,int,int)> getter)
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
    std::fill_n(&itemXPos[0], sizeof(itemXPos)/sizeof(itemXPos[0]), -1);
}

int DataGrid::AddItem(const char *header,const char * value, int pos)
{
    int len=strlen(header);
    this->itemsHeader[this->itemNum]=new char[len+1];
    strcpy(this->itemsHeader[this->itemNum],header);

    len=strlen(value);
    this->itemsValue[this->itemNum]=new char[len+1];
    strcpy(this->itemsValue[this->itemNum],value);
    this->itemXPos[this->itemNum] = pos;
    this->itemNum++;
    return 0;
}

void DataGrid::SetPos(int x,int y){
    this->xNum = x;
    this->yNum = y;
}

void DataGrid::SetMaxXY(int mx,int my){
    this->xMax = mx;
    this->yMax = my;
}

void DataGrid::SetMod(char m){
    this->mod = m;
}

void DataGrid::Reset(){
    xNum = 0;
    yNum = 0;
    mod = 'x';
}

void DataGrid::ClearItems()
{
    for(int i=0;i<this->itemNum;i++){

        if(this->itemsHeader[i]!=NULL){
            delete this->itemsHeader[i];
            this->itemsHeader[i]=NULL;
        }
        if(this->itemsValue[i]!=NULL){
            delete this->itemsValue[i];
            this->itemsValue[i]=NULL;
        }
    }
    itemNum=0;
    std::fill_n(&itemXPos[0], sizeof(itemXPos)/sizeof(itemXPos[0]), -1);
}

void DataGrid::OnDraw()
{
    //x代表不同类的数据,y代表同类数据.
    this->getter(this->mod, this->xNum, this->yNum);
    DisplayDevice *disp = this->win->GetDisplay();
    disp->SetBrush(0, 0);
    disp->FillRectangle(x,y, width, height);
    disp->SetPen(0, 1);


    auto step = (this->itemNum < 2)? 0 : 128 / this->itemNum;
    auto len = (this->itemNum < 2)? 128 : 128 / this->itemNum;

    for (int i = 0; i < this->itemNum; i++)
    {
        // disp->DrawText(this->itemsHeader[i], x + i*step, y, len);
        // disp->DrawText(this->itemsValue[i], x + i*step, y+16, len);
        if(-1 != this->itemXPos[i]){
            disp->DrawText(this->itemsHeader[i], x + i*step, y, len);
            disp->DrawText(this->itemsValue[i], x + i*step, y+16, len);
            // disp->DrawText(this->itemsHeader[i], this->itemXPos[i], y, 64);
            // disp->DrawText(this->itemsValue[i], this->itemXPos[i], y+16, 64);
        }else{
            disp->DrawText(this->itemsHeader[i], x + i*step, y, len);
            disp->DrawText(this->itemsValue[i], x + i*step, y+16, len);
            // disp->DrawText(this->itemsHeader[i], x + i*step, y, 64);
            // disp->DrawText(this->itemsValue[i], x+i*step, y+16, 64);
        }
    }
}

void DataGrid::ProcessKey(int kMod, int keyVal)
{    
    SPDLOG_TRACE("------2 DataGrid ProcessKey, kmod:{0} val:{1} mod:{2} xM:{3} x:{4} yM:{5} y:{6}", kMod, keyVal, this->mod, xMax,xNum,yMax,yNum);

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
                }else if('y' == this->mod){
                    this->mod = 'x';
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