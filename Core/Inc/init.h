//версия cmsis

#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"

void GPIO_Ini(void);

// Управление светодиодами: 1 = PB3 (общий с кнопкой 1), 2 = PA5, 3 = PA6, 4 = PA7
void led_on(uint8_t num);
void led_off(uint8_t num);

// Чтение кнопок: 1 = PB3 (кнопка 1), 2 = PB4 (кнопка 2); возвращает 1, если нажата 
uint8_t btn_pressed(uint8_t num);


void delay_ms(uint32_t ms);

#endif 

///////////////////////////////////////////////////
// версия с макросами
///////////////////////////////////////////////////

/*
#ifndef INIT_H
#define INIT_H


#include <stdint.h>
////
//Собственные директивы: адреса регистров (прямое обращение к памяти)
////

#define RCC_AHB1ENR_REG   (*(uint32_t*)(0x40023800UL + 0x30UL))

#define GPIOA_MODER_REG   (*(uint32_t*)(0x40020000UL + 0x00UL))
#define GPIOA_BSRR_REG    (*(uint32_t*)(0x40020000UL + 0x18UL))

#define GPIOB_MODER_REG   (*(uint32_t*)(0x40020400UL + 0x00UL))
#define GPIOB_PUPDR_REG   (*(uint32_t*)(0x40020400UL + 0x0CUL))
#define GPIOB_IDR_REG     (*(uint32_t*)(0x40020400UL + 0x10UL))
#define GPIOB_BSRR_REG    (*(uint32_t*)(0x40020400UL + 0x18UL))

////
//Маски битов и значения полей
////

// Тактирование портов 
#define RCC_GPIOA_EN      0x01UL
#define RCC_GPIOB_EN      0x02UL

// Общий пин PB3 (LED1 + BTN1), поле биты 7:6 
#define MODER3_FIELD      0x00C0UL
#define MODER3_OUT        0x0040UL          // 01 = выход 
#define PUPDR3_FIELD      0x00C0UL
#define PUPDR3_UP         0x0040UL          // 01 = pull-up 
#define IDR3_BIT          0x0008UL
#define BSRR3_SET         0x00000008UL
#define BSRR3_RESET       0x00080000UL

// Кнопка 2 PB4, поле биты 9:8
#define MODER4_FIELD      0x0300UL
#define PUPDR4_FIELD      0x0300UL
#define PUPDR4_UP         0x0100UL
#define IDR4_BIT          0x0010UL

// Светодиоды порта A: PA5, PA6, PA7
#define MODER5_OUT        0x0400UL
#define MODER6_OUT        0x1000UL
#define MODER7_OUT        0x4000UL
#define BSRR5_SET         0x00000020UL
#define BSRR6_SET         0x00000040UL
#define BSRR7_SET         0x00000080UL
#define BSRR5_RESET       0x00200000UL
#define BSRR6_RESET       0x00400000UL
#define BSRR7_RESET       0x00800000UL

//составные макросы побитовых операций
#define BIT_SET(REG, BIT)   ((REG) |= (BIT))
#define BIT_CLR(REG, BIT)   ((REG) &= ~(BIT))
#define BIT_READ(REG, BIT)  ((REG) & (BIT))
#define REG_WRITE(REG, VAL) ((REG) = (VAL))

//Прототипы функций 
void    GPIO_Ini(void);
void    led_on(uint8_t num);
void    led_off(uint8_t num);
uint8_t btn_pressed(uint8_t num);
void    delay_ms(uint32_t ms);

#endif
*/

///////////////////////////////////////////////////
// версия без использования cmsis и макросов
///////////////////////////////////////////////////

/*
#ifndef INIT_H
#define INIT_H

#include <stdint.h>

#define RCC_AHB1ENR     (*(uint32_t *)0x40023830u)

#define GPIOA_MODER     (*(uint32_t *)0x40020000u)
#define GPIOA_BSRR      (*(uint32_t *)0x40020018u)

#define GPIOB_MODER     (*(uint32_t *)0x40020400u)
#define GPIOB_PUPDR     (*(uint32_t *)0x4002040Cu)
#define GPIOB_IDR       (*(uint32_t *)0x40020410u)
#define GPIOB_BSRR      (*(uint32_t *)0x40020418u)

void    GPIO_Ini(void);
void    led_on(uint8_t num);
void    led_off(uint8_t num);
uint8_t btn_pressed(uint8_t num);
void    delay_ms(uint32_t ms);

#endif
*/

