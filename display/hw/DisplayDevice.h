#ifndef __DISPLAYDEVICE_H__
#define __DISPLAYDEVICE_H__

#include <string>
using std::string;
using std::wstring;

using namespace std;
namespace display
{
namespace hw
{
class DisplayDevice
{

public:
    virtual void SetBrush(int style, int color) = 0;
    virtual void ClearScreen() = 0;
    virtual void DrawCaret(int x, int y, int width, int height) = 0;
    virtual void SetPen(int style, int color) = 0;
    virtual int DrawText(const char *txt, int x, int y) = 0;
    virtual int DrawText(const char *txt, int x, int y,int length) = 0;
    virtual void DrawLine(int xstart, int ystart, int xend, int yend) = 0;
    virtual void DrawRectangle(int x, int y, int width, int height) = 0;
    virtual void DrawEllipse(int x, int y, int width, int height) = 0;
    virtual void FillRectangle(int x, int y, int width, int height) = 0;
    virtual void FillEllipse(int x, int y, int width, int height) = 0;
    //double buffer
    virtual void Flush() = 0;
};
} // namespace hw

} // namespace display

#endif