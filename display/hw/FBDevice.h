
#ifndef __FBDEVICE_H__
#define __FBDEVICE_H__

#include "DisplayDevice.h"

namespace display
{
namespace hw
{
class FBDevice : public DisplayDevice
{
private:
    int fbFd;
    char *frameBuffer;
    int penColor = 1;
    int brushColor = 0;
    char doubleBuffer[512];

public:
    int Open(const char *name);
    int Close();
    void ClearScreen();
    void DrawCaret(int x, int y, int width, int height);
    int DrawText(const char *txt, int x, int y);
    int DrawText(const char *txt, int x, int y,int length);
    void DrawLine(int xstart, int ystart, int xend, int yend);
    void DrawRectangle(int x, int y, int width, int height);
    void DrawEllipse(int x, int y, int width, int height);
    void FillRectangle(int x, int y, int width, int height);
    void FillEllipse(int x, int y, int width, int height);
    void SetBrush(int style, int color);
    void SetPen(int style, int color);
    void Flush();
};
} // namespace hw

} // namespace display

#endif