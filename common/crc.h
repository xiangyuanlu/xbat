#ifndef XWEB_CRC_H
#define XWEB_CRC_H
unsigned short int CheckCRC(unsigned char *array, int length);
unsigned short int ComputeCRC(const unsigned char* buffer, int length);
#endif //XWEB_CRC_H