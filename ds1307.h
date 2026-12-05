#include "..//inc//stm32.h"


void DS1307_SetDateTime(unsigned char hour,
                        unsigned char minute,
                        unsigned char second,
                        unsigned char date,
                        unsigned char month,
                        unsigned char year,
                        unsigned char day);

int DS1307_ReadDateTime(unsigned char *data);

unsigned char Decimal_To_BCD(unsigned char value);

unsigned char BCD_To_Decimal(unsigned char value);

