

#include "ListAutoScroll.h"

#include "../Window.h"
#include "../EventHandler.h"

#include <linux/input.h>

#include <string.h>

namespace display
{
namespace wm
{

namespace widget
{

ListAutoScroll::ListAutoScroll(Window *w, int x, int y, int width, int height)
{
    this->win = w;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
    scrollStop=false;
    
    this->itemNum = 0;
    this->drawOffset=0;
    
}

int ListAutoScroll::AddItem(const char *header,const char * value)
{
    int len=strlen(header);
    this->itemsHeader[this->itemNum]=new char[len+1];
    strcpy(this->itemsHeader[this->itemNum],header);

    len=strlen(value);
    this->itemsValue[this->itemNum]=new char[len+1];
    strcpy(this->itemsValue[this->itemNum],value);
    this->itemNum++;
    return 0;
}
void ListAutoScroll::ClearItems()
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

void ListAutoScroll::SetItemWidth(int width){
    if(width <0){
        ItemWidth=128/2;
    }else{
        ItemWidth=width;
    }
}

void ListAutoScroll::OnTimer()
{
    this->tickNum++;
    if (this->tickNum > 5)
    {
        if(!scrollStop){
            int maxDrawOffset=itemNum*ItemWidth-128;
            int newOffset=drawOffset;
            if(newOffset<maxDrawOffset){
                newOffset+=16;
            }else{
                newOffset=0;
            }
            if(newOffset!=drawOffset){
                drawOffset=newOffset;
                this->win->Redraw();
            }
        }
        
       
        this->tickNum = 0;
    }
}

void ListAutoScroll::OnDraw()
{
    DisplayDevice *disp = this->win->GetDisplay();
    
    disp->SetBrush(0, 0);
    disp->FillRectangle(x,y, width, height);
    disp->SetPen(0, 1);
    int offsetStart=0;
    int offsetEnd=0;
    int offset=drawOffset;
    for (int i = 0; i < this->itemNum; i++)
    {
        offsetStart=offsetEnd;
        offsetEnd+=ItemWidth;
        if (offsetEnd<offset) continue;
        int startOffset=offsetStart-offset;
        if (startOffset>=128){
            break;
        }
        disp->DrawText(this->itemsHeader[i], startOffset, 0,ItemWidth);
        disp->DrawText(this->itemsValue[i], startOffset, 16,ItemWidth);

        
    }
}
void ListAutoScroll::ProcessKey(int kMod, int keyVal)
{
    if (kMod == 0)
    { //key_down

        switch (keyVal)
        {
        case KEY_ENTER:
            scrollStop=!scrollStop;
            break;
        }
    }
}

void ListAutoScroll::StartScroll() {
    scrollStop = false;
}

} // namespace widget
} // namespace wm
} // namespace display