#include "..//inc//stm32.h"
#include "..//inc//ds1307.h"
#include "..//inc//i2c.h"

/* Convert decimal to BCD */
unsigned char Decimal_To_BCD(unsigned char value)
{
    return ((value / 10) << 4) | (value % 10);
}

/* Convert BCD to decimal */
unsigned char BCD_To_Decimal(unsigned char value)
{
    return ((value >> 4) * 10) + (value & 0x0F);
}

/* Set DS1307 date and time */
void DS1307_SetDateTime(unsigned char hour,
                        unsigned char minute,
                        unsigned char second,
                        unsigned char date,
                        unsigned char month,
                        unsigned char year,
                        unsigned char day)
{
    unsigned char data[7];

    data[0] = Decimal_To_BCD(second) & 0x7F;
    data[1] = Decimal_To_BCD(minute);
    data[2] = Decimal_To_BCD(hour);
    data[3] = Decimal_To_BCD(day);
    data[4] = Decimal_To_BCD(date);
    data[5] = Decimal_To_BCD(month);
    data[6] = Decimal_To_BCD(year);

    I2C1_Write(0x68, 0x00, data, 7);
}

/* Read DS1307 date and time */
int DS1307_ReadDateTime(unsigned char *data)
{
    return I2C1_Read(0x68, 0x00, data, 7);
}
