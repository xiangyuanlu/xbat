#include "crc.h"
unsigned short int CheckCRC(unsigned char *array, int length) {
    unsigned short int crc_ta[16] = {
        0x0000,0x1021,0x2042,0x3063,0x4084,0x50a5,0x60c6,0x70e7,
        0x8108,0x9129,0xa14a,0xb16b,0xc18c,0xd1ad,0xe1ce,0xf1ef
    };
    unsigned short int crc;
    unsigned char da;
    crc = 0;
    while (length-- != 0) {
        da = ((unsigned char)(crc / 256)) / 16;
        crc <<= 4;
        crc ^= crc_ta[da ^ (*array / 16)];
        da = ((unsigned char)(crc / 256)) / 16;
        crc <<= 4;
        crc ^= crc_ta[da ^ (*array & 0x0f)];
        array++;
    }
    return crc;
}
