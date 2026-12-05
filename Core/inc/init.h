#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"   

#define LED_COUNT        4U


#define DEBOUNCE_MS      30U
#define LONG_MS          1500U
#define VERY_LONG_MS     3500U
#define BLINK_SLOW_MS    500U
#define BLINK_FAST_MS    100U


#define LOOPS_PER_MS     1240UL

//макросы
#define LED2_MODER         (*(volatile uint32_t*)(0x40020400UL + 0x00UL))
#define LED2_BSRR          (*(volatile uint32_t*)(0x40020400UL + 0x18UL))
#define LED2_MODE_OUT      0x00004000UL   
#define LED2_SET           0x00000080UL   
#define LED2_RESET         0x00800000UL   
#define MY_SET_BIT(REG, BIT)   ((REG) |= (BIT))


void     GPIO_Init(void);
void     Tick_1ms(void);          // пауза 1 мс + увеличение счётчика 
uint32_t millis(void);
uint8_t  BTN_IsPressed(void);
void     LED_Write(uint8_t mask);

#endif