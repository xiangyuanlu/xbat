

#include "TextEditV3.h"

#include "../../hw/DisplayDevice.h"

#include "../EventHandler.h"

#include <linux/input.h>

#include <iostream>
#include <spdlog/spdlog.h>

namespace display
{

namespace wm
{

namespace widget
{

TextEditV3::TextEditV3(Window *win, int x, int y, int width, int height)
{
    this->win = win;
    this->x = x;
    this->y = y;
    this->width = width;
    this->height = height;
    this->passwd = false;
    is_time = false;
    this->textLen = 0;
    memset(this->text,0, 64);
    this->defaultText.clear();
}
void TextEditV3::OnTimer()
{
    this->tickNum++;
    if (this->tickNum > 5)
    {
        this->showCaret = !this->showCaret;
        this->win->Redraw();
        this->tickNum = 0;
    }
}
void TextEditV3::OnDraw()
{

    DisplayDevice *disp = this->win->GetDisplay();

    disp->SetBrush(0, 0);

    disp->FillRectangle(x, y, width, height);

    disp->SetPen(0, 1);
    int tipWidth = disp->DrawText(this->tipMsg, x, y);
    if (textLen >= 0)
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
    if (showCaret && textLen < maxInputLen)
    {

        disp->DrawCaret(x + tipWidth + this->textLen * 8, y + 16, 8, 0);
    }
}

//1 如果是电压,up down的步进距离不一致, 电压备选只有 2 6 12
//2 up down的范围不同,组号是[1 - 16],其余是[0 - 9]
//3 edit长度不一样,比如端口四位 0520,电池号三位010,enter键是跳到下一位还是输入完成?
//5 设置内阻测试开始时间,23:50 enter键需要跳过 :

//Edit要增加元素: range: Vector,
// skippos  Vector : 比如内阻测试时间中的 : 要i跳过
// edit的目标长度

//number edit
//group edit
//time edit
//number list   位数    max值
//实时数据的上下翻的页面,也是一个控件.
void TextEditV3::BackStep(){
    return;
}

void TextEditV3::ProcessKey(int kMod, int keyVal)
{
    //esc go back to parent
    if (kMod == 0)
    { //key_down
        switch (keyVal)
        {
        case KEY_DOWN:
            if(this->textLen == maxInputLen){
                break;
            }
            if(0 == this->text[textLen]){
                this->text[textLen] = '0';
            }else if('0' == this->text[textLen]){
                this->text[textLen] = '9';
            }else{
                this->text[textLen] -= 1;
            }
            this->textPasswd[textLen] = text[textLen];
            this->win->Redraw();
            break;
        case KEY_UP:
            if(this->textLen == maxInputLen){
                break;
            }
            if(0 == this->text[textLen]){
                this->text[textLen] = '0';
            }else if('9' == this->text[textLen]){
                this->text[textLen] = '0';
            }else{
                this->text[textLen] += 1;
            }
            this->textPasswd[textLen] = text[textLen];
            this->win->Redraw();
            break;
        case KEY_ENTER:
            if(textLen < maxInputLen){
                this->textPasswd[textLen] = '*';
                this->textLen += 1;
            }
            //jump :
            if(true == is_time && 2 == textLen){
                textLen += 1;
            }
            SPDLOG_TRACE("01 ---------- textLen:{0}  is_time:{1}  text:{2}  max:{3}", this->textLen,is_time, text, maxInputLen);
            if ((this->textLen == maxInputLen) && (nullptr != this->eventHandler))
            {
                SPDLOG_TRACE(" ---------- finish");
                this->eventHandler->OnInputFinished(this, this->text);
                return;
            }
            break;
        default:
            break;
        }
    }
}

void TextEditV3::SetTipMessage(char *tipMsg)
{
    this->tipMsg = tipMsg;
}
void TextEditV3::SetPassword(bool passwd)
{
    this->passwd = passwd;
}

void TextEditV3::SwitchTime(bool ts){
    is_time = ts;
}

void TextEditV3::SetMaxInputLength(int length)
{
    this->maxInputLen = length;
}

void TextEditV3::SetDefaultText(const std::string &txt){
    defaultText = txt;
}

void TextEditV3::ClearText()
{
    // this->text[0] = 0;
    memset(this->text,0, 64);
    this->textLen = 0;
    this->caretIndex = 0;
    if(true == defaultText.empty()){
        for (int i=0; i<maxInputLen;i++){
            text[i] = '0';
        }
    }else{
        strncpy(text,defaultText.c_str(), defaultText.length());
    }
    if(true == passwd){
        for (int i=0; i<maxInputLen;i++){
            this->textPasswd[i] = '*';
        }
    }
}

std::string TextEditV3::GetText(){
    std::string rst;
    rst.assign(this->text, this->text+this->textLen);
    return rst;
}


} // namespace widget

} // namespace wm
} // namespace display