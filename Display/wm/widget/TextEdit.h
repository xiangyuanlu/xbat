#ifndef __TEXTEDIT_H__
#define __TEXTEDIT_H__

#include "../Widget.h"
#include "../Window.h"

namespace display
{

namespace wm
{

namespace widget
{

class TextEdit : public Widget
{

private:
    bool password;
    char text[64];
    char textPasswd[64];
    int textLen = 0;
    char *tipMsg;
    bool passwd;
    int maxInputLen;
    int tickNum = 0;
    bool showCaret = false;
    int caretIndex = 0;

protected:
    void OnDraw();
    void OnTimer();
    void ProcessKey(int kMod, int keyVal);

public:
    TextEdit(Window *win, int x, int y, int width, int height);

    void SetTipMessage(char *tipMsg);
    void SetPassword(bool passwd);

    void SetMaxInputLength(int length);

    void ClearText();
};

} // namespace widget
} // namespace wm
} // namespace display

#endif