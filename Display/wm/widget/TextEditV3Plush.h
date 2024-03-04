#ifndef __TEXTEDIT_V3_PLUS_H__
#define __TEXTEDIT_V3_PLUS_H__

#include "../Widget.h"
#include "../Window.h"
#include <string.h>
#include <vector.h>
namespace display
{

namespace wm
{

namespace widget
{

class TextEditV3Plus : public Widget
{

private:
    char text[64];
    int textLen = 0;    //already input len
    char *tipMsg;
    int maxInputLen;
    int tickNum = 0;
    bool showCaret = false;
    int caretIndex = 0;
    std::string defaultText;
    std::vector<std::string> items;

protected:
    void OnDraw();
    void OnTimer();
    void ProcessKey(int kMod, int keyVal);

public:
    TextEditV3Plus(Window *win, int x, int y, int width, int height);

    void SetTipMessage(char *tipMsg);

    void SetMaxInputLength(int length);
    void SetDefaultText(const std::string &txt);

    void ClearText();
    std::string GetText();
};

} // namespace widget
} // namespace wm
} // namespace display

#endif