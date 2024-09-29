#include "Label.h"

#include "../Window.h"

#include <string.h>

namespace display
{

namespace wm
{

namespace widget
{
Label::Label(Window *w, int x, int y, int width, int height)
{
    this->win = w;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
}

void Label::OnDraw()
{
    DisplayDevice *disp = this->win->GetDisplay();
    disp->SetBrush(0, 0);
    disp->FillRectangle(x, y, width, height);
    disp->SetPen(0, 1);
    disp->DrawText(this->text, x, y);
}
void Label::ProcessKey(int kMod, int keyVal)
{
}

void Label::SetText(const char *txt)
{
    strcpy(this->text, txt);
    this->win->Redraw();
}

void Label::ClearText(){
    memset(text, 0, 32);
}

} // namespace widget

} // namespace wm
  // namespace wm
} // namespace display