

#include "ListBox.h"

#include "../Window.h"
#include "../EventHandler.h"

#include <linux/input.h>



namespace display
{
namespace wm
{

namespace widget
{

ListBox::ListBox(Window *w, int x, int y, int width, int height, bool showArrow)
{
    this->win = w;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;

    this->showArrow = showArrow;

    this->itemNum = 0;
    this->dispItemNum = height / 16;
    this->selectIndex = 0;
    this->dispIndex = 0;
}

int ListBox::AddItem(char *item)
{
    this->items[this->itemNum] = item;
    this->itemNum++;
    return 0;
}
void ListBox::SetItem(int index, char *item)
{
    if (index >= 0 && index < this->itemNum)
    {
        this->items[index] = item;
    }
}

void ListBox::SetSelectIndex(int index){
    if (index >= 0 && index < this->itemNum)
    {
        selectIndex = index;
        if (this->dispIndex > this->selectIndex)
        {
            this->dispIndex = this->selectIndex;
        }
        if (this->dispIndex <= this->selectIndex - this->dispItemNum)
        {
            this->dispIndex = this->selectIndex - this->dispItemNum + 1;
        }
    }
}

int ListBox::GetSelectIndex(){
    return selectIndex;
}

void ListBox::OnDraw()
{
    DisplayDevice *disp = this->win->GetDisplay();
    if (!disp) return;
    int offset = this->showArrow ? 16 : 0;
    disp->SetBrush(0, 0);
    disp->FillRectangle(x, y, width, height);
    for (int i = 0; i < dispItemNum; i++)
    {
        int index = this->dispIndex + i;
        if (index >= this->itemNum)
            break;
        if (index == this->selectIndex)
        {
            if (this->showArrow)
            {
                disp->SetPen(0, 1);
                disp->DrawText("→", this->x, this->y + i * 16);
            }

            disp->SetBrush(0, 1);
            disp->FillRectangle(this->x + offset, this->y + i * 16, this->width - offset, 16);
            disp->SetPen(0, 0);
            disp->DrawText(this->items[index], this->x + offset, this->y + i * 16);
        }
        else
        {
            disp->SetPen(0, 1);
            disp->DrawText(this->items[index], this->x + offset, this->y + i * 16);
        }
    }
}
void ListBox::ProcessKey(int kMod, int keyVal)
{
    if (kMod == 0)
    { //key_down

        switch (keyVal)
        {
        case KEY_UP:
            if (this->selectIndex > 0)
            {
                this->selectIndex--;
                if (this->dispIndex > this->selectIndex)
                {
                    this->dispIndex = this->selectIndex;
                }

                this->win->Redraw();
            }
            break;
        case KEY_DOWN:
            if (this->selectIndex < this->itemNum - 1)
            {
                this->selectIndex++;
                if (this->dispIndex <= this->selectIndex - this->dispItemNum)
                {
                    this->dispIndex = this->selectIndex - this->dispItemNum + 1;
                }

                this->win->Redraw();
            }
            break;
        case KEY_ENTER:
            if (this->eventHandler != nullptr)
            {
                this->eventHandler->OnItemSelected(this, this->selectIndex);
            }
            break;
        }
    }
}

} // namespace widget
} // namespace wm
} // namespace display