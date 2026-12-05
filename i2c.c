
#include "..//inc//stm32.h"
#include "..//inc//i2c.h"

/* Wait for hardware flag */
int I2C_Wait(unsigned int flag)
{
    int timeout = 100000;

    while ((I2C1_SR1 & flag) == 0)
    {
        /* Check I2C error flags */
        if (I2C1_SR1 & 0x0F00)
        {
            I2C1_SR1 &= ~0x0F00;
            return 0;
        }

        if (timeout <= 0)
            return 0;

        timeout--;
    }

    return 1;
}

/* Generate START */
int I2C_Start(void)
{
    I2C1_CR1 |= (1 << 8);

    return I2C_Wait(1 << 0);
}

/* Generate STOP */
void I2C_Stop(void)
{
    I2C1_CR1 |= (1 << 9);
}

/* Clear ADDR flag */
void I2C_ClearADDR(void)
{
    volatile unsigned int temp;

    temp = I2C1_SR1;
    temp = I2C1_SR2;

    (void)temp;
}

/* Send slave address */
int I2C_SendAddress(unsigned char address)
{
    I2C1_DR = address;

    if (!I2C_Wait(1 << 1))
        return 0;

    I2C_ClearADDR();

    return 1;
}

/* Initialize I2C1 */
void I2C1_Init(void)
{
    /* Enable GPIOB clock */
    RCC_AHB1ENR |= (1 << 1);

    /* Enable I2C1 clock */
    RCC_APB1ENR |= (1 << 21);

    /* PB6 and PB7 alternate function */
    GPIOB_MODER &= ~(0xF << 12);
    GPIOB_MODER |= (0xA << 12);

    /* Open drain */
    GPIOB_OTYPER |= (3 << 6);

    /* High speed */
    GPIOB_OSPEEDR |= (0xF << 12);

    /* AF4 for PB6 and PB7 */
    GPIOB_AFRL &= ~(0xFFUL << 24);
    GPIOB_AFRL |= (0x44UL << 24);

    /* Reset I2C configuration */
    I2C1_CR1 = 0;

    /* APB1 clock = 16 MHz */
    I2C1_CR2 = 16;

    /* I2C speed = 100 kHz */
    I2C1_CCR = 80;
    I2C1_TRISE = 17;

    /* Enable I2C */
    I2C1_CR1 |= (1 << 0);
}

/* Check whether device is connected */
int I2C1_IsDeviceReady(unsigned char address)
{
    if (!I2C_Start())
        return 0;

    I2C1_DR = address << 1;

    if (!I2C_Wait(1 << 1))
    {
        I2C_Stop();
        return 0;
    }

    I2C_ClearADDR();
    I2C_Stop();

    return 1;
}

/* Write data to I2C device */
int I2C1_Write(unsigned char address,
               unsigned char reg,
               unsigned char *data,
               int length)
{
    int i;

    if (!I2C_Start())
        return 0;

    /* Send slave address */
    if (!I2C_SendAddress(address << 1))
        goto error;

    /* Send register address */
    I2C1_DR = reg;

    if (!I2C_Wait(1 << 7))
        goto error;

    /* Send data bytes */
    for (i = 0; i < length; i++)
    {
        I2C1_DR = data[i];

        if (!I2C_Wait(1 << 7))
            goto error;
    }

    /* Wait for byte transfer finished */
    if (!I2C_Wait(1 << 2))
        goto error;

    I2C_Stop();

    return 1;

error:

    I2C_Stop();
    return 0;
}

/* Read data from I2C device */
int I2C1_Read(unsigned char address,
              unsigned char reg,
              unsigned char *data,
              int length)
{
    int i;

    if (length <= 0 || length == 2)
        return 0;

    /* Generate START */
    if (!I2C_Start())
        return 0;

    /* Send slave address in write mode */
    if (!I2C_SendAddress(address << 1))
        goto error;

    /* Select register */
    I2C1_DR = reg;

    if (!I2C_Wait(1 << 7))
        goto error;

    /* Wait until byte transfer finished */
    if (!I2C_Wait(1 << 2))
        goto error;

    /* Generate repeated START */
    if (!I2C_Start())
        goto error;

    /* Send slave address in read mode */
    I2C1_DR = (address << 1) | 1;

    if (!I2C_Wait(1 << 1))
        goto error;

    if (length == 1)
    {
        /* Disable ACK */
        I2C1_CR1 &= ~(1 << 10);

        I2C_ClearADDR();

        /* Generate STOP */
        I2C_Stop();

        if (!I2C_Wait(1 << 6))
            goto error;

        data[0] = I2C1_DR;
    }
    else
    {
        /* Enable ACK */
        I2C1_CR1 |= (1 << 10);

        I2C_ClearADDR();

        /* Receive bytes until 3 bytes remain */
        for (i = 0; i < length - 3; i++)
        {
            if (!I2C_Wait(1 << 6))
                goto error;

            data[i] = I2C1_DR;
        }

        /* Wait for BTF */
        if (!I2C_Wait(1 << 2))
            goto error;

        /* Disable ACK */
        I2C1_CR1 &= ~(1 << 10);

        /* Read first of final 3 bytes */
        data[length - 3] = I2C1_DR;

        /* Wait for BTF again */
        if (!I2C_Wait(1 << 2))
            goto error;

        /* Generate STOP */
        I2C_Stop();

        /* Read remaining bytes */
        data[length - 2] = I2C1_DR;
        data[length - 1] = I2C1_DR;
    }

    /* Enable ACK for next transaction */
    I2C1_CR1 |= (1 << 10);

    return 1;

error:

    I2C_Stop();
    I2C1_CR1 |= (1 << 10);

    return 0;
}
