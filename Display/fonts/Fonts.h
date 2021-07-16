
#include <stdint.h>
#include <iconv.h>
namespace display
{
namespace fonts
{

class Fonts
{
public:
    static const uint8_t *GetHZK16();
    static const uint8_t *GetASC16();

    static int U2G(char* utf8,char *gb2312,int length);

};

} // namespace fonts
} // namespace display