
#include "IPEditV3.h"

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

IPEditV3::IPEditV3(Window *w, int x, int y, int width, int height)
{
    this->win = w;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;

    memcpy(this->ip, "192.168.001.001", 16);
    // this->caretIndex = 14;
}

void IPEditV3::OnDraw()
{
    DisplayDevice *disp = this->win->GetDisplay();

    disp->SetBrush(0, 0);

    disp->FillRectangle(x, y, width, height);

    disp->SetPen(0, 1);
    disp->DrawText(this->ip, x, y);

    if (showCaret)
    {
        disp->DrawCaret(x + this->caretIndex * 8, y + 16, 8, 0);
    }
}

void IPEditV3::OnTimer()
{
    this->tickNum++;
    if (this->tickNum > 5)
    {
        this->showCaret = !this->showCaret;
        this->win->Redraw();
        this->tickNum = 0;
    }
}

void IPEditV3::ProcessKey(int kMod, int keyVal)
{
    //KEY_MENU 在 Window中处理
    if (kMod == 0)
    { //key_down
        if (keyVal >= KEY_1 && keyVal <= KEY_0)
        {

            int val = keyVal - 1;
            if (val >= 10)
                val = 0;
            this->ip[this->caretIndex] = '0' + val;

            if (this->caretIndex < 14)
            {
                this->caretIndex++;
                if ((this->caretIndex & 0x03) == 0x03) //过到点号
                {
                    this->caretIndex++;
                }
            }

            this->win->Redraw();
        }
        else if (keyVal == KEY_UP)
        {
            if (this->caretIndex > 0)
            {
                this->caretIndex--;
                if ((this->caretIndex & 0x03) == 0x03) //过到点号
                {
                    this->caretIndex--;
                }
                this->win->Redraw();
            }
        }
        else if (keyVal == KEY_DOWN)
        {
            if (this->caretIndex < 14)
            {
                this->caretIndex++;
                if ((this->caretIndex & 0x03) == 0x03) //过到点号
                {
                    this->caretIndex++;
                }
            }

            this->win->Redraw();
        }
        else if (keyVal == KEY_ENTER)
        {
            if (this->caretIndex < 14)
            {
                this->ip[this->caretIndex] = '0' + this->curNum;
                this->caretIndex++;
                if ((this->caretIndex & 0x03) == 0x03) //过到点号
                {
                    this->caretIndex++;
                }
            }

            this->win->Redraw();
            }else if (this->eventHandler != nullptr){
                this->eventHandler->OnInputFinished(this, this->ip);
            }
        }
}

void IPEditV3::SetIP(const char *ip)
{
    strcpy(this->ip, ip);
    // this->caretIndex = 0;
    this->win->Redraw();
}

} // namespace widget
} // namespace wm
} // namespace display
