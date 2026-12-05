#include "..//inc//stm32.h"

void UART1_Init(void)
{
    RCC_AHB1ENR |= (1<<0);
    RCC_APB2ENR |= (1<<4);

    // PA9 alternate function mode
    GPIOA_MODER &= ~(3<<18);
    GPIOA_MODER |= (2<<18);

    // PA9 AF7
    GPIOA_AFRH &= ~(15<<4);
    GPIOA_AFRH |= (7<<4);

    USART1_CR1 = 0;
    USART1_BRR = 0x0683;

    USART1_CR1 |= (1<<3);
    USART1_CR1 |= (1<<13);
}

void UART2_Init(void)
{
    RCC_AHB1ENR |= (1<<0);
    RCC_APB1ENR |= (1<<17);

    // PA2 and PA3 alternate function mode
    GPIOA_MODER &= ~(15<<4);
    GPIOA_MODER |= (10<<4);

    // PA2 and PA3 AF7
    GPIOA_AFRL &= ~(255<<8);
    GPIOA_AFRL |= (119<<8);

    USART2_CR1 = 0;
    USART2_BRR = 0x0683;

    USART2_CR1 |= (1<<2);
    USART2_CR1 |= (1<<13);
}

void UART1_SendChar(char data)
{
    while(!(USART1_SR & (1<<7)));

    USART1_DR = data;
}

void UART1_SendString(char *str)
{
    while(*str)
    {
        UART1_SendChar(*str);
        str++;
    }
}

char UART2_ReceiveChar(void)
{
    while(!(USART2_SR & (1<<5)));

    return USART2_DR;
}
