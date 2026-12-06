#ifndef __INIT_H
#define __INIT_H

#include "stm32f4xx.h"
#include <stdint.h>

#define MY_RCC_AHB1ENR   *(uint32_t*)(0x40023800UL + 0x30UL)
#define RCC_GPIOB        (1UL << 1)
#define RCC_GPIOC        (1UL << 2)
#define RCC_GPIOE        (1UL << 4)

#define MY_GPIOB_MODER   *(uint32_t*)(0x40020400UL + 0x00UL)
#define MY_GPIOB_BSRR    *(uint32_t*)(0x40020400UL + 0x18UL)

#define MY_GPIOC_MODER   *(uint32_t*)(0x40020800UL + 0x00UL)
#define MY_GPIOC_IDR     *(uint32_t*)(0x40020800UL + 0x10UL)

#define MY_GPIOE_MODER   *(uint32_t*)(0x40021000UL + 0x00UL)
#define MY_GPIOE_PUPDR   *(uint32_t*)(0x40021000UL + 0x0CUL)
#define MY_GPIOE_IDR     *(uint32_t*)(0x40021000UL + 0x10UL)

#define LED_GREEN_ON     (1UL << 0)
#define LED_GREEN_OFF    (1UL << 16)
#define LED_BLUE_ON      (1UL << 7)
#define LED_BLUE_OFF     (1UL << 23)
#define LED_RED_ON       (1UL << 14)
#define LED_RED_OFF      (1UL << 30)

#define BTN1_MASK        (1UL << 13)
#define BTN2_MASK        (1UL << 2)
#define BTN3_MASK        (1UL << 4)
#define BTN4_MASK        (1UL << 5)

#define BIT_SET(REG, VAL)   ((REG) |= (VAL))
#define BIT_CLEAR(REG, VAL) ((REG) &= ~(VAL))
#define BIT_READ(REG, VAL)  ((REG) & (VAL))

void ___init_with_mem(void);
void ___run_with_mem(void);

void ___init_with_macro(void);
void ___run_with_macro(void);

void ___init_with_CMSIS(void);
void ___run_with_CMSIS(void);

void ___run_dop_task(void);

#endif 
