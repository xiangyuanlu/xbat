#ifndef __TEXTEDIT_V3_H__
#define __TEXTEDIT_V3_H__

#include "../Widget.h"
#include "../Window.h"
#include <string.h>

namespace display
{

namespace wm
{

namespace widget
{

class TextEditV3 : public Widget
{

private:
    bool is_time;  //time len =5 and txt[2] = ':'
    bool password;
    char text[64];
    char textPasswd[64];
    int textLen = 0;    //already input len
    char *tipMsg;
    bool passwd;
    int maxInputLen;
    int tickNum = 0;
    bool showCaret = false;
    int caretIndex = 0;
    std::string defaultText;

protected:
    void OnDraw();
    void OnTimer();
    void ProcessKey(int kMod, int keyVal);
    void BackStep();

public:
    TextEditV3(Window *win, int x, int y, int width, int height);

    void SetTipMessage(char *tipMsg);
    void SetPassword(bool passwd);
    void SwitchTime(bool ts);
    void SetMaxInputLength(int length);
    void SetDefaultText(const std::string &txt);

    void ClearText();
    std::string GetText();
    void ResetXY();
};

} // namespace widget
} // namespace wm
} // namespace display

#endif