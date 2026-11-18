#ifndef __INIT_H
#define __INIT_H

#include "stm32f4xx.h"
#include <stdint.h>

/* Макросы тактирования */
#define MY_RCC_AHB1ENR   *(volatile uint32_t*)(0x40023800UL + 0x30UL)
#define RCC_GPIOB        (1UL << 1)
#define RCC_GPIOC        (1UL << 2)
#define RCC_GPIOE        (1UL << 4)

/* Макросы регистров GPIOB (Светодиоды) */
#define MY_GPIOB_MODER   *(volatile uint32_t*)(0x40020400UL + 0x00UL)
#define MY_GPIOB_BSRR    *(volatile uint32_t*)(0x40020400UL + 0x18UL)

/* Макросы регистров GPIOC (Кнопка 1 - PC13) */
#define MY_GPIOC_MODER   *(volatile uint32_t*)(0x40020800UL + 0x00UL)
#define MY_GPIOC_IDR     *(volatile uint32_t*)(0x40020800UL + 0x10UL)

/* Макросы регистров GPIOE (Кнопки 2, 3, 4 - PE2, PE4, PE5) */
#define MY_GPIOE_MODER   *(volatile uint32_t*)(0x40021000UL + 0x00UL)
#define MY_GPIOE_PUPDR   *(volatile uint32_t*)(0x40021000UL + 0x0CUL)
#define MY_GPIOE_IDR     *(volatile uint32_t*)(0x40021000UL + 0x10UL)

/* Универсальные битовые макросы из вашего примера */
#define BIT_SET(REG, VAL)   ((REG) |= (VAL))
#define BIT_CLEAR(REG, VAL) ((REG) &= ~(VAL))
#define BIT_READ(REG, VAL)  ((REG) & (VAL))

/* Прототипы функций инициализации для трёх версий */
void ___init_with_mem(void);
void ___init_with_macro(void);
void ___init_with_CMSIS(void);

#endif /* __INIT_H */
