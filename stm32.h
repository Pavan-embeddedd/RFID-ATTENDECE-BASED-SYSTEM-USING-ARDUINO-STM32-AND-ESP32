/*
File Name: STM32F401RBT6
Description: Contains Board Specification Details
*/
//PHSYSICAL ADDRESS OF REGISTER = BASE ADDRESS + OFFSET ADDRESS

/*-------------------------BASE ADDRESSES ZONE -------------------------------------*/

//BASE ADDRESSES OF PERIPHERAL BUS
#define AHB1_BASEADDER    0x40020000
#define APB1_BASEADDER    0x40000000
#define APB2_BASEADDER    0x40010000
#define AHB2_BASEADDER    0x50000000


//BASE ADDRESSES OF RTC
#define RCC_BASEADDER     0X40023800

//GPIO BASE ADDRESSES
#define GPIOA_BASEADDER   0x40020000
#define GPIOB_BASEADDER   0X40020400
#define GPIOC_BASEADDER   0x40020800 

//SYSCGF
#define SYSCFG_BASEADDER	0x40013800

//EXTI BASE ADDRESSES
#define EXTI_BASEADDER		0x40013C00

//NVIC BASE ADDRESSES
#define NVIC_BASEADDER		0xE000E100

//SYSTICK TIMER ADDRESSES
#define STK_BASEADDER			0xE000E010

//ADC ADDRESSES
#define ADC_BASEADDER			0x40012000


//UART BASE ADDRESSES
#define USART1_BASEADDER	0x40011000
#define USART2_BASEADDER	0x40004400 
#define USART6_BASEADDER	0x40011400

//I2C BASE ADDRESSES
#define I2C1_BASEADDER 		0x40005400

//SPI BASE ADDRESSSES
#define SPI1_BASEADDER		0x40013000
#define SPI2_BASEADDER		0x40003800

//RTC BASE ADDRESSES
#define RTC_BASEADDER			0x40002800

/*-----------------------------PHYSICAL ADDRESSES------------------------------------*/

//RCC	
#define RCC_AHB1ENR				*(int*)(RCC_BASEADDER + 0X30)  //OFFSET IS 0X30
#define RCC_APB1ENR				*(int*)(RCC_BASEADDER + 0X40)	 //OFFSET IS 0X40
#define RCC_APB2ENR				*(int*)(RCC_BASEADDER + 0X44)	 //OFFSET IS 0X44


//GPIOA		MODER,ODR,IDR,PUPDR,AFRL,AFRH,OTYPER
#define GPIOA_MODER				*(int*)(GPIOA_BASEADDER + 0X00)
#define GPIOA_ODR					*(int*)(GPIOA_BASEADDER + 0X14)
#define GPIOA_IDR					*(int*)(GPIOA_BASEADDER + 0x10)
#define GPIOA_PUPDR				*(int*)(GPIOA_BASEADDER + 0x0C)
#define GPIOA_AFRL				*(int*)(GPIOA_BASEADDER + 0x20)
#define GPIOA_AFRH				*(int*)(GPIOA_BASEADDER + 0x24)
#define GPIOA_OTYPER			*(int*)(GPIOA_BASEADDER + 0x04)

//GPIOB		MODER,ODR,IDR,PUPDR
#define GPIOB_MODER				*(int*)(GPIOB_BASEADDER + 0X00)
#define GPIOB_ODR					*(int*)(GPIOB_BASEADDER + 0X14)
#define GPIOB_IDR					*(int*)(GPIOB_BASEADDER + 0x10)
#define GPIOB_PUPDR				*(int*)(GPIOB_BASEADDER + 0x0C)
#define GPIOB_AFRL				*(int*)(GPIOB_BASEADDER + 0x20)
#define GPIOB_AFRH				*(int*)(GPIOB_BASEADDER + 0x24)
#define GPIOB_OTYPER			*(int*)(GPIOB_BASEADDER + 0x04)
#define GPIOB_OSPEEDR  (*(volatile unsigned int *)0x40020408)
	
//GPIOC		MODER,ODR,IDR,PUPDR
#define GPIOC_MODER				*(int*)(GPIOC_BASEADDER + 0X00)
#define GPIOC_ODR					*(int*)(GPIOC_BASEADDER + 0X14)
#define GPIOC_IDR					*(int*)(GPIOC_BASEADDER + 0x10)
#define GPIOC_PUPDR				*(int*)(GPIOC_BASEADDER + 0x0C)
#define GPIOC_AFRL				*(int*)(GPIOC_BASEADDER + 0x20)
#define GPIOC_AFRH				*(int*)(GPIOC_BASEADDER + 0x24)
#define GPIOC_OTYPER			*(int*)(GPIOC_BASEADDER + 0x04)

//SYSCFG 	EXTICR3
#define SYSCFG_EXTICR3		*(int*)(SYSCFG_BASEADDER + 0X10)

// EXTI FTSR,IMR,PR
#define EXTI_FTSR					*(int*)(EXTI_BASEADDER + 0X0C)
#define EXTI_IMR					*(int*)(EXTI_BASEADDER + 0X00)
#define EXTI_PR						*(int*)(EXTI_BASEADDER + 0x14)

// NVIC ,ISER0,ISER1
#define NVIC_ISER0				*(int*)(NVIC_BASEADDER + 0X00)
#define NVIC_ISER1				*(int*)(NVIC_BASEADDER + 0X04)

//STK CTRL,LOAD,VAL
#define STK_CTRL					*(int*)(STK_BASEADDER + 0x00)
#define STK_LOAD					*(int*)(STK_BASEADDER + 0x04)
#define STK_VAL						*(int*)(STK_BASEADDER + 0x08)

// ADC  SQR3,CR2,SR,DR,SQR1
#define ADC_SQR3          *(int*)(ADC_BASEADDER + 0x34)
#define ADC_SQR1					*(int*)(ADC_BASEADDER + 0x2C)
#define ADC_CR2           *(int*)(ADC_BASEADDER + 0x08)
#define ADC_SR            *(int*)(ADC_BASEADDER + 0x00)
#define ADC_DR            *(int*)(ADC_BASEADDER + 0x4C)
#define ADC_CR1           *(int*)(ADC_BASEADDER + 0x04)
	

//USART_1 SR,DR
#define USART1_SR					*(int*)(USART1_BASEADDER + 0x00)
#define USART1_DR					*(int*)(USART1_BASEADDER + 0x04)
#define USART1_BRR				*(int*)(USART1_BASEADDER + 0x08)
#define USART1_CR1				*(int*)(USART1_BASEADDER + 0x0C)

//USART_2 SR,DR
#define USART2_SR					*(int*)(USART2_BASEADDER + 0x00)
#define USART2_DR					*(int*)(USART2_BASEADDER + 0x04)
#define USART2_BRR				*(int*)(USART2_BASEADDER + 0x08)
#define USART2_CR1				*(int*)(USART2_BASEADDER + 0x0C)

//USART_6 SR,DR,BRR,CR1
#define USART6_SR					*(int*)(USART6_BASEADDER + 0X00)
#define USART6_DR					*(int*)(USART6_BASEADDER + 0X04)
#define USART6_BRR				*(int*)(USART6_BASEADDER + 0X08)
#define USART6_CR1				*(int*)(USART6_BASEADDER + 0X0C)
	
//SPI_2 CR1,CR2,SR,DR
#define SPI2_CR1					*(int*)(SPI2_BASEADDER + 0X00)
#define SPI2_CR2					*(int*)(SPI2_BASEADDER + 0X04)
#define SPI2_SR						*(int*)(SPI2_BASEADDER + 0X08)
#define SPI2_DR						*(int*)(SPI2_BASEADDER + 0X0C)
	
//I2C_1 CR1,CR2,SR1,SR2,DR,OAR1,OAR2
#define I2C1_CR1					*(int*)(I2C1_BASEADDER + 0x00)
#define I2C1_CR2					*(int*)(I2C1_BASEADDER + 0x04)
#define I2C1_OAR1					*(int*)(I2C1_BASEADDER + 0x08)
#define I2C1_OAR2					*(int*)(I2C1_BASEADDER + 0x0C)
#define I2C1_DR 					*(int*)(I2C1_BASEADDER + 0x10)
#define I2C1_SR1					*(int*)(I2C1_BASEADDER + 0x14)
#define I2C1_SR2					*(int*)(I2C1_BASEADDER + 0x18)
#define I2C1_CCR					*(int*)(I2C1_BASEADDER + 0x1C)
#define I2C1_TRISE				*(int*)(I2C1_BASEADDER + 0x20)
	
//rtc registers
#define RCC_CSR       (*(volatile unsigned int *)0x40023874)
#define RCC_BDCR      (*(volatile unsigned int *)0x40023870)

#define PWR_CR        (*(volatile unsigned int *)0x40007000)

#define RTC_TR        (*(volatile unsigned int *)0x40002800)
#define RTC_DR        (*(volatile unsigned int *)0x40002804)
#define RTC_ISR       (*(volatile unsigned int *)0x4000280C)
#define RTC_PRER      (*(volatile unsigned int *)0x40002810)
#define RTC_WPR       (*(volatile unsigned int *)0x40002824)
#define RTC_BKP0R     (*(volatile unsigned int *)0x40002850)
