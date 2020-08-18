

#include "TextEdit.h"

#include "../../hw/DisplayDevice.h"

#include "../EventHandler.h"

#include <linux/input.h>

#include <iostream>

namespace display
{

namespace wm
{

namespace widget
{

TextEdit::TextEdit(Window *win, int x, int y, int width, int height)
{
    this->win = win;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
    this->maxInputLen = 16;
    this->passwd = false;
}
void TextEdit::OnTimer()
{
    this->tickNum++;
    if (this->tickNum > 5)
    {
        this->showCaret = !this->showCaret;
        this->win->Redraw();
        this->tickNum = 0;
    }
}
void TextEdit::OnDraw()
{
    DisplayDevice *disp = this->win->GetDisplay();

    disp->SetBrush(0, 0);

    disp->FillRectangle(x, y, width, height);

    disp->SetPen(0, 1);
    int tipWidth = disp->DrawText(this->tipMsg, x, y);
    if (textLen > 0)
    {
        if (this->passwd)
        {
            disp->DrawText(this->textPasswd, x + tipWidth, y);
        }
        else
        {
            disp->DrawText(this->text, x + tipWidth, y);
        }
    }
    if (showCaret)
    {

        disp->DrawCaret(x + tipWidth + this->caretIndex * 8, y + 16, 8, 0);
    }
}
void TextEdit::ProcessKey(int kMod, int keyVal)
{
    if (kMod == 0)
    { //key_down

        if (keyVal >= KEY_1 && keyVal <= KEY_0)
        {

            int val = keyVal - 1;
            if (val >= 10)
                val = 0;
            if (this->caretIndex >= textLen)
            {
                if (textLen >= this->maxInputLen)
                    return;
                this->text[textLen] = '0' + val;
                this->textPasswd[textLen] = '*';
                this->textLen++;
                this->caretIndex = this->textLen;
                this->text[textLen] = 0;
                this->textPasswd[textLen] = 0;
            }
            else
            {
                this->text[this->caretIndex] = '0' + val;
                this->textPasswd[this->caretIndex] = '*';
                this->caretIndex++;
            }

            this->win->Redraw();
        }
        else if (keyVal == KEY_LEFT)
        {
            if (this->caretIndex > 0)
            {
                this->caretIndex--;
                this->win->Redraw();
            }
        }
        else if (keyVal == KEY_RIGHT)
        {
            if (this->caretIndex < this->textLen)
            {
                this->caretIndex++;
                this->win->Redraw();
            }
        }
        else if (keyVal == KEY_ENTER)
        {

            if (this->eventHandler != nullptr)
            {
                this->eventHandler->OnInputFinished(this, this->text);
            }
        }
    }
}

void TextEdit::SetTipMessage(char *tipMsg)
{
    this->tipMsg = tipMsg;
}
void TextEdit::SetPassword(bool passwd)
{
    this->passwd = passwd;
}

void TextEdit::SetMaxInputLength(int length)
{
    this->maxInputLen = length;
}

void TextEdit::ClearText()
{
    this->text[0] = 0;
    this->textLen = 0;
    this->caretIndex = 0;
}

} // namespace widget

} // namespace wm
} // namespace display