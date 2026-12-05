#include "..//inc//stm32.h"

#include "stm32.h"

#define RS 4
#define RW 5
#define EN 8

#define D4 0
#define D5 1
#define D6 2
#define D7 3

void lcd_init(void);
void lcd_string(char arr[]);
void lcd_data(char data);
void lcd_cmd(char data);

void higher_nibble(char data);
void lower_nibble(char data);

void delay(int a);



