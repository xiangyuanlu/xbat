

#include "DataGrid.h"

#include "../Window.h"
#include "../EventHandler.h"

#include <linux/input.h>

#include <string.h>
#include <spdlog/spdlog.h>

namespace display
{
namespace wm
{

namespace widget
{

DataGrid::DataGrid(Window *w, int x, int y, int width, int height, bool showArrow,std::function<std::string(char,int,int)> getter)
{
    this->win = w;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
    this->showArrow = showArrow;
    this->getter = getter;
    this->itemNum = 0;
}

int DataGrid::AddItem(const char *header,const char * value)
{
    SPDLOG_TRACE("------ DataGrid AddItem, header:{0}  val:{1}", header, value);

    int len=strlen(header);
    this->itemsHeader[this->itemNum]=new char[len+1];
    strcpy(this->itemsHeader[this->itemNum],header);

    len=strlen(value);
    this->itemsValue[this->itemNum]=new char[len+1];
    strcpy(this->itemsValue[this->itemNum],value);
    this->itemNum++;
    return 0;
}

void DataGrid::SetPos(int x,int y){
    this->xNum = x;
    this->yNum = y;
}

void DataGrid::SetMod(char m){
    this->mod = m;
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
}

void DataGrid::OnDraw()
{
    this->getter(this->mod, this->xNum, this->yNum-1);
    SPDLOG_TRACE("------ DataGrid ondraw, itemNum:{0}", this->itemNum);
    DisplayDevice *disp = this->win->GetDisplay();

    disp->SetBrush(0, 0);
    disp->FillRectangle(x,y, width, height);
    disp->SetPen(0, 1);

    // for (int i = 0; i < this->itemNum; i++)
    // {
    //     disp->DrawText(this->itemsHeader[i], x, y);
    //     disp->DrawText(this->itemsValue[i], x, y+16);
    // }
    if(this->itemNum > 0){
        disp->DrawText(this->itemsHeader[this->itemNum -1], x, y);
        disp->DrawText(this->itemsValue[this->itemNum -1], x, y+16);
    }
}

void DataGrid::ProcessKey(int kMod, int keyVal)
{    
    SPDLOG_TRACE("------ DataGrid ProcessKey, mod:{0} val:{1}", kMod, keyVal);

    if (kMod == 0)
    { //key_down
        switch (keyVal)
        {
        case KEY_UP:
            if('x' == this->mod){
                std::string rst = this->getter(this->mod, this->xNum, this->yNum-1);
                if("FAILED" != rst){
                    this->yNum = -1;
                    this->win->Redraw();
                }
            }else if('y' == this->mod){
                std::string rst = this->getter(this->mod, this->xNum-1, this->yNum);
                if("FAILED" != rst){
                    this->xNum -= 1;
                    this->win->Redraw();
                }
            }
            //only redraw if new data
            break;
        case KEY_DOWN:

            break;
        case KEY_ENTER:
                std::string rst = this->getter(this->mod, this->xNum, this->yNum);
                if("FAILED" != rst){
                    this->xNum -= 1;
                    this->win->Redraw();
                }
            if('x' == this->mod){
                this->mod = 'y';
            }
            break;
        }
    }
}

} // namespace widget
} // namespace wm
} // namespace display