#include "..//inc//stm32.h"
#include "..//inc//lcd.h" 
#include <stdio.h>

void delay(int a)
{
    int i;

    for(i = 0; i < 1667 * a; i++);
}

void lcd_pulse_enable(void)
{
    GPIOB_ODR &= ~(1 << EN);
    delay(1);

    GPIOB_ODR |= (1 << EN);
    delay(1);

    GPIOB_ODR &= ~(1 << EN);
    delay(1);
}

void lower_nibble(char data)
{
    GPIOB_ODR &= ~(0x0F << D4);

    GPIOB_ODR |= (data & 0x0F) << D4;

    lcd_pulse_enable();
}

void higher_nibble(char data)
{
    GPIOB_ODR &= ~(0x0F << D4);

    GPIOB_ODR |= ((data >> 4) & 0x0F) << D4;

    lcd_pulse_enable();
}

void lcd_cmd(char data)
{
    GPIOB_ODR &= ~(1 << RS);
    GPIOB_ODR &= ~(1 << RW);

    higher_nibble(data);
    lower_nibble(data);

    delay(2);
}

void lcd_data(char data)
{
    GPIOB_ODR |= (1 << RS);
    GPIOB_ODR &= ~(1 << RW);

    higher_nibble(data);
    lower_nibble(data);

    delay(2);
}

void lcd_string(char arr[])
{
    int i;

    for(i = 0; arr[i] != '\0'; i++)
    {
        lcd_data(arr[i]);
    }
}

void lcd_init(void)
{
    // Enable GPIOB clock
    RCC_AHB1ENR |= (1 << 1);

    // Configure PB0-PB5 and PB8 as output
    GPIOB_MODER &= ~((3 << 0) |
                     (3 << 2) |
                     (3 << 4) |
                     (3 << 6) |
                     (3 << 8) |
                     (3 << 10) |
                     (3 << 16));

    GPIOB_MODER |=  ((1 << 0) |
                     (1 << 2) |
                     (1 << 4) |
                     (1 << 6) |
                     (1 << 8) |
                     (1 << 10) |
                     (1 << 16));

    // Initial LCD power-up delay
    delay(50);

    GPIOB_ODR &= ~((1 << RS) |
                   (1 << RW) |
                   (1 << EN));

    // Initialize LCD in 4-bit mode
    lcd_cmd(0x33);
    lcd_cmd(0x32);
    lcd_cmd(0x28);

    // Display ON, cursor OFF
    lcd_cmd(0x0C);

    // Entry mode
    lcd_cmd(0x06);

    // Clear display
    lcd_cmd(0x01);

    delay(2);
}



	
	

