
#include "..//inc//stm32.h"
#include "..//inc//lcd.h"
//#include "..//inc//gpio.h"
#include "..//inc//uart.h"
#include <string.h>

/* UART receiving from Arduino UNO */
char rx;
char rx_buffer[40];
int rx_index = 0;
int receiving = 0;

/* Selected employee */
int selected_employee = -1;

/* Employee details */
char *employee_ids[4] =
{
    "SPX001",
    "SPX002",
    "SPX003",
    "SPX004"
};

char *employee_names[4] =
{
    "Pavan",
    "Jeevan",
    "Chinni",
    "Vishwa"
};

/* Attendance data */
int logged[4] = {0, 0, 0, 0};

int tea_count[4] = {0, 0, 0, 0};
int lunch_count[4] = {0, 0, 0, 0};

/*
active_break:
0 = No break
1 = Tea break
2 = Lunch break
*/

int active_break[4] = {0, 0, 0, 0};


/* LCD display */
void LCD_Show(char *line1, char *line2)
{
    lcd_cmd(0x01);

    lcd_cmd(0x80);
    lcd_string(line1);

    lcd_cmd(0xC0);
    lcd_string(line2);
}


/* Home screen */
void Home_Screen(void)
{
    LCD_Show("RFID ATTENDANCE", "SCAN YOUR CARD");
}


/* Show options */
void Show_Options(void)
{
    LCD_Show("1.Tea 2.Lunch", "3.Exit");
}


/* Send attendance event to ESP32 */
void Send_Event(char *event, int index)
{
    UART1_SendString(event);
    UART1_SendString(",");
    UART1_SendString(employee_ids[index]);
    UART1_SendString(",");
    UART1_SendString(employee_names[index]);
    UART1_SendString("\r\n");
}


/* GPIO initialization */
void GPIO_Init(void)
{
    RCC_AHB1ENR |= (1 << 1) | (1 << 2);

    /* PC8, PC9, PC10 input */
    GPIOC_MODER &= ~((3 << 16) |
                    (3 << 18) |
                    (3 << 20));

    /* Internal pull-up */
    GPIOC_PUPDR &= ~((3 << 16) |
                    (3 << 18) |
                    (3 << 20));

    GPIOC_PUPDR |= ((1 << 16) |
                    (1 << 18) |
                    (1 << 20));

    /* PB12 buzzer output */
    GPIOB_MODER &= ~(3 << 24);
    GPIOB_MODER |= (1 << 24);

    GPIOB_ODR &= ~(1 << 12);
}


/* Buzzer */
void Buzzer_Beep(int count)
{
    int i;

    for(i = 0; i < count; i++)
    {
        GPIOB_ODR |= (1 << 12);
        delay(100);

        GPIOB_ODR &= ~(1 << 12);
        delay(100);
    }
}


/* Find employee */
int Get_Employee_Index(char *id)
{
    int i;

    for(i = 0; i < 4; i++)
    {
        if(strcmp(id, employee_ids[i]) == 0)
        {
            return i;
        }
    }

    return -1;
}


/* Process RFID data from Arduino */
void Process_RFID(char *data)
{
    char id[10];

    int i = 0;
    int j = 0;
    int index;

    /* Extract employee ID */
    while(data[i] != ',' &&
          data[i] != '\0' &&
          j < 9)
    {
        id[j] = data[i];

        i++;
        j++;
    }

    id[j] = '\0';

    index = Get_Employee_Index(id);

    /* Unknown card */
    if(index == -1)
    {
        selected_employee = -1;

        LCD_Show("ACCESS DENIED", "UNKNOWN CARD");

        Buzzer_Beep(3);

        delay(1500);

        Home_Screen();

        return;
    }

    /* Employee not logged in - LOGIN */
    if(logged[index] == 0)
    {
        logged[index] = 1;

        selected_employee = -1;

        LCD_Show("LOGIN SUCCESS", employee_names[index]);

        Buzzer_Beep(1);

        /* Send login event to ESP32 */
        Send_Event("LOGIN", index);

        delay(1500);

        Home_Screen();

        return;
    }

    /* Employee already on TEA BREAK */
    if(active_break[index] == 1)
    {
        active_break[index] = 0;

        selected_employee = -1;

        LCD_Show("TEA BREAK END", employee_names[index]);

        Buzzer_Beep(1);

        /* Send tea end event */
        Send_Event("TEA_END", index);

        delay(1500);

        Home_Screen();

        return;
    }

    /* Employee already on LUNCH BREAK */
    if(active_break[index] == 2)
    {
        active_break[index] = 0;

        selected_employee = -1;

        LCD_Show("LUNCH BREAK END", employee_names[index]);

        Buzzer_Beep(1);

        /* Send lunch end event */
        Send_Event("LUNCH_END", index);

        delay(1500);

        Home_Screen();

        return;
    }

    /* Logged-in employee with no active break */
    selected_employee = index;

    Show_Options();

    Buzzer_Beep(1);
}


/* UART receiver from Arduino UNO */
void UART_Check(void)
{
    while(USART2_SR & (1 << 5))
    {
        rx = USART2_DR;

        if(rx == '<')
        {
            rx_index = 0;
            receiving = 1;
        }
        else if(rx == '>')
        {
            if(receiving == 1)
            {
                rx_buffer[rx_index] = '\0';

                if(rx_index > 0)
                {
                    Process_RFID(rx_buffer);
                }
            }

            rx_index = 0;
            receiving = 0;
        }
        else
        {
            if(receiving == 1)
            {
                if(rx_index < 39)
                {
                    rx_buffer[rx_index++] = rx;
                }
                else
                {
                    rx_index = 0;
                    receiving = 0;
                }
            }
        }
    }
}


/* Button checking */
void Check_Buttons(void)
{
    int index;

    if(selected_employee == -1)
    {
        return;
    }

    index = selected_employee;

    if(logged[index] == 0)
    {
        selected_employee = -1;
        return;
    }

    /* PC8 - TEA BREAK */
    if((GPIOC_IDR & (1 << 8)) == 0)
    {
        delay(20);

        if((GPIOC_IDR & (1 << 8)) == 0)
        {
            if(active_break[index] == 0 &&
               tea_count[index] < 3)
            {
                tea_count[index]++;

                active_break[index] = 1;

                LCD_Show("TEA BREAK START",
                         employee_names[index]);

                Buzzer_Beep(1);

                /* Send tea start event */
                Send_Event("TEA_START", index);
            }
            else
            {
                LCD_Show("TEA NOT ALLOWED",
                         employee_names[index]);

                Buzzer_Beep(2);
            }

            while((GPIOC_IDR & (1 << 8)) == 0);

            delay(20);

            selected_employee = -1;

            delay(1500);

            Home_Screen();

            return;
        }
    }

    /* PC9 - LUNCH BREAK */
    if((GPIOC_IDR & (1 << 9)) == 0)
    {
        delay(20);

        if((GPIOC_IDR & (1 << 9)) == 0)
        {
            if(active_break[index] == 0 &&
               lunch_count[index] < 1)
            {
                lunch_count[index]++;

                active_break[index] = 2;

                LCD_Show("LUNCH BREAK START",
                         employee_names[index]);

                Buzzer_Beep(2);

                /* Send lunch start event */
                Send_Event("LUNCH_START", index);
            }
            else
            {
                LCD_Show("LUNCH NOT ALLOWED",
                         employee_names[index]);

                Buzzer_Beep(2);
            }

            while((GPIOC_IDR & (1 << 9)) == 0);

            delay(20);

            selected_employee = -1;

            delay(1500);

            Home_Screen();

            return;
        }
    }

    /* PC10 - EXIT / LOGOUT */
    if((GPIOC_IDR & (1 << 10)) == 0)
    {
        delay(20);

        if((GPIOC_IDR & (1 << 10)) == 0)
        {
            if(active_break[index] == 0)
            {
                logged[index] = 0;

                LCD_Show("LOGOUT SUCCESS",
                         employee_names[index]);

                Buzzer_Beep(3);

                /* Send logout event */
                Send_Event("LOGOUT", index);
            }
            else
            {
                LCD_Show("END YOUR BREAK",
                         "THEN LOGOUT");

                Buzzer_Beep(2);
            }

            while((GPIOC_IDR & (1 << 10)) == 0);

            delay(20);

            selected_employee = -1;

            delay(1500);

            Home_Screen();

            return;
        }
    }
}


/* MAIN FUNCTION */
int main(void)
{
    lcd_init();

    GPIO_Init();

    /* Arduino UNO communication */
    UART2_Init();

    /* ESP32 communication */
    UART1_Init();

    Home_Screen();

    while(1)
    {
        UART_Check();

        Check_Buttons();
    }
}
