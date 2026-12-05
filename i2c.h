#include "..//inc//stm32.h"


void I2C1_Init(void);

int I2C1_IsDeviceReady(unsigned char address);

int I2C1_Write(unsigned char address,
               unsigned char reg,
               unsigned char *data,
               int length);

int I2C1_Read(unsigned char address,
              unsigned char reg,
              unsigned char *data,
              int length);
