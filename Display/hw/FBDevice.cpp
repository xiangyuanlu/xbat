
#include <iostream>

#include "FBDevice.h"
#include "Fonts.h"

#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>
#include <stdio.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <linux/kd.h>
#include <sys/mman.h>
#include <sys/ioctl.h>
#include <sys/time.h>
#include <string.h>
#include <errno.h>

using namespace display::fonts;

namespace display
{
namespace hw
{
int FBDevice::Open(const char *name)
{

    this->fbFd = open(name, O_RDWR);
    if (this->fbFd < 0)
    {
        return -1;
    }
    struct fb_fix_screeninfo finfo;
    if (ioctl(this->fbFd, FBIOGET_FSCREENINFO, &finfo) == -1)
    {
        return -2;
    }
    /* Figure out the size of the screen in bytes */
    int screensize = finfo.smem_len;

    /* Map the device to memory */
    this->frameBuffer = (char *)mmap(NULL, 128 * 32 / 8, PROT_READ | PROT_WRITE, MAP_SHARED, this->fbFd, 0);

    if (this->frameBuffer == MAP_FAILED)
    {
        return -3;
    }
    for (int i = 0; i < 512; i++)
    {
        this->frameBuffer[i] = 0;
        this->doubleBuffer[i] = 0;
    }

    return 0;
}

int FBDevice::Close()
{
    return 0;
}

void FBDevice::SetBrush(int style, int color)
{
    this->brushColor = color;
}
void FBDevice::SetPen(int style, int color)
{
    this->penColor = color;
}
void FBDevice::Flush()
{
    for (int i = 0; i < 512; i++)
    {
        this->frameBuffer[i] = this->doubleBuffer[i];
    }
}

void FBDevice::ClearScreen()
{
    for (int i = 0; i < 512; i++)
    {
        this->doubleBuffer[i] = 0;
    }
}

void FBDevice::DrawCaret(int xPos, int yPos, int width, int height)
{
    int color = this->penColor;
    if (width > 0)
    {

        for (int i = 0; i < width; i++)
        {
            for (int j = 0; j < 2; j++)
            {
                int x = xPos + i;
                int y = yPos - j;
                if (x >= 128 || y >= 32)
                {
                    continue;
                }
                // int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
                int byteIndex = (y * 16) + (x / 8); //y*16+x/8

                int bitIndex = (x & 0x7);
                if (color)
                {
                    this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);
                }
                else
                {
                    this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] & ~(1 << bitIndex);
                }
            }
        }
    }
    else if (height > 0)
    {
        for (int i = 0; i < height; i++)
        {
            for (int j = 0; j < 2; j++)
            {
                int x = xPos + j;
                int y = yPos + i;
                if (x >= 128 || y >= 32)
                {
                    continue;
                }
                int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
                int bitIndex = (x & 0x7);
                if (color)
                {
                    this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);
                }
                else
                {
                    this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] & ~(1 << bitIndex);
                }
            }
        }
    }
}

int FBDevice::DrawText(const char *txtUtf, int xPos, int yPos)
{

    const uint8_t *hzk = Fonts::GetHZK16();
    const uint8_t *asc = Fonts::GetASC16();

    int color = this->penColor;
    int index = 0;
    int txtWidth = 0;

    char txt[256];
    Fonts::U2G((char*)txtUtf,txt,256);
    while (txt[index] != 0)
    {
        if ((uint8_t)txt[index] < 0xa0)
        {
            int offset = (uint8_t)txt[index] * 16;
            const uint8_t *zm = asc + offset;
            for (int j = 0; j < 16; j++)
            {
                for (int k = 0; k < 8; k++)
                {
                    int x = xPos + txtWidth + k;
                    int y = yPos + j;
                    if (x >= 128 || y >= 32 || x < 0 || y < 0)
                    {
                        continue;
                    }
                    int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
                    int bitIndex = (x & 0x7);
                    if (((zm[j] >> (7 - k)) & 0x1))
                    {
                        if (color)
                        {
                            this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);
                        }
                        else
                        {
                            this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] & ~(1 << bitIndex);
                        }
                    }
                }
            }
            index++;
            txtWidth += 8;
        }
        else
        {
            int qh = (uint8_t)txt[index] - 0xa0;
            int wh = (uint8_t)txt[index + 1] - 0xa0;
            int offset = (94 * (qh - 1) + (wh - 1)) * 32;
            const uint8_t *zm = hzk + offset;

            for (int j = 0; j < 16; j++)
            {
                for (int i = 0; i < 2; i++)
                {
                    for (int k = 0; k < 8; k++)
                    {
                        int x = xPos + txtWidth + 8 * i + k;
                        int y = yPos + j;
                        if (x >= 128 || y >= 32 || x < 0 || y < 0)
                        {
                            continue;
                        }
                        int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
                        int bitIndex = (x & 0x7);
                        if (((zm[j * 2 + i] >> (7 - k)) & 0x1))
                        {
                            if (color)
                            {
                                this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);
                            }
                            else
                            {
                                this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] & ~(1 << bitIndex);
                            }
                        }
                    }
                }
            }
            index += 2;
            txtWidth += 16;
        }
    }

    return txtWidth;
}

int FBDevice::DrawText(const char *txtUtf, int xPos, int yPos,int length)
{

    const uint8_t *hzk = Fonts::GetHZK16();
    const uint8_t *asc = Fonts::GetASC16();

    int color = this->penColor;
    int index = 0;
    int txtWidth = 0;
    char txt[256];
    Fonts::U2G((char*)txtUtf,txt,256);
    while (txt[index] != 0)
    {
        if ((uint8_t)txt[index] < 0xa0)
        {
            int offset = (uint8_t)txt[index] * 16;
            const uint8_t *zm = asc + offset;
            for (int j = 0; j < 16; j++)
            {
                for (int k = 0; k < 8; k++)
                {
                    int x = xPos + txtWidth + k;
                    int y = yPos + j;
                    if(txtWidth + k>length) continue;
                    if (x >= 128 || y >= 32 || x < 0 || y < 0)
                    {
                        continue;
                    }
                    int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
                    int bitIndex = (x & 0x7);
                    if (((zm[j] >> (7 - k)) & 0x1))
                    {
                        if (color)
                        {
                            this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);
                        }
                        else
                        {
                            this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] & ~(1 << bitIndex);
                        }
                    }
                }
            }
            index++;
            txtWidth += 8;
        }
        else
        {
            int qh = (uint8_t)txt[index] - 0xa0;
            int wh = (uint8_t)txt[index + 1] - 0xa0;
            int offset = (94 * (qh - 1) + (wh - 1)) * 32;
            const uint8_t *zm = hzk + offset;

            for (int j = 0; j < 16; j++)
            {
                for (int i = 0; i < 2; i++)
                {
                    for (int k = 0; k < 8; k++)
                    {
                        int x = xPos + txtWidth + 8 * i + k;
                        int y = yPos + j;
                        if(txtWidth + 8 * i + k >length) continue;
                        if (x >= 128 || y >= 32 || x < 0 || y < 0)
                        {
                            continue;
                        }
                        int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
                        int bitIndex = (x & 0x7);
                        if (((zm[j * 2 + i] >> (7 - k)) & 0x1))
                        {
                            if (color)
                            {
                                this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);
                            }
                            else
                            {
                                this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] & ~(1 << bitIndex);
                            }
                        }
                    }
                }
            }
            index += 2;
            txtWidth += 16;
        }
    }

    return txtWidth;
}


void FBDevice::DrawLine(int x1, int y1, int x2, int y2)
{
    int x = x1;
    int y = y1;
    int dx = abs(x2 - x1);
    int dy = abs(y2 - y1);
    int s1 = x2 > x1 ? 1 : -1;
    int s2 = y2 > y1 ? 1 : -1;

    char interchange = 0; // 默认不互换 dx、dy
    if (dy > dx)          // 当斜率大于 1 时，dx、dy 互换
    {
        int temp = dx;
        dx = dy;
        dy = temp;
        interchange = 1;
    }

    int p = 2 * dy - dx;
    for (int i = 0; i < dx; i++)
    {
        if (x >= 128 || y >= 32)
        {
            continue;
        }
        // pic[y][x] = 1;
        int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
        int bitIndex = (x & 0x7);
        this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);

        if (p >= 0)
        {
            if (!interchange) // 当斜率 < 1 时，选取上下象素点
                y += s2;
            else // 当斜率 > 1 时，选取左右象素点
                x += s1;
            p -= 2 * dx;
        }
        if (!interchange)
            x += s1; // 当斜率 < 1 时，选取 x 为步长
        else
            y += s2; // 当斜率 > 1 时，选取 y 为步长
        p += 2 * dy;
    }
}
void FBDevice::DrawRectangle(int x, int y, int width, int height)
{
}
void FBDevice::DrawEllipse(int x, int y, int width, int height)
{
}
void FBDevice::FillRectangle(int xPos, int yPos, int width, int height)
{
    int color = this->brushColor;
    for (int i = 0; i < width; i++)
    {
        for (int j = 0; j < height; j++)
        {

            int x = xPos + i;
            int y = yPos + j;
            if (x >= 128 || y >= 32)
            {
                continue;
            }
            // int byteIndex = (y << 4) + (x >> 3); //y*16+x/8
            int byteIndex = (y * 16) + (x / 8); //y*16+x/8
            int bitIndex = (x & 0x7);
            if (color)
            {
                this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] | (1 << bitIndex);
            }
            else
            {
                this->doubleBuffer[byteIndex] = this->doubleBuffer[byteIndex] & ~(1 << bitIndex);
            }
        }
    }
}
void FBDevice::FillEllipse(int x, int y, int width, int height)
{
}
} // namespace hw
} // namespace display
