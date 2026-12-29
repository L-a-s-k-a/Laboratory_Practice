#ifndef INIT_H
#define INIT_H

#include <stdint.h>
#include "stm32f4xx.h"

// Светодиоды: PF13 (LED1), PE9 (LED2), PE11 (LED3), PF14 (LED4), PE13 (LED5), PF15 (LED6)
// Кнопки: PG2 (кнопка 1), PD2 (кнопка 2), PG3 (кнопка 3)

// ===== Собственные макросы (для LED2 на PE9) =====
#define RCC_AHB1ENR      *(uint32_t *)(0x40023800UL + 0x30UL)
#define RCC_GPIOE_EN     0x10UL

#define GPIOE_MODER      *(uint32_t *)(0x40021000UL + 0x00UL)
#define GPIOE_OTYPER     *(uint32_t *)(0x40021000UL + 0x04UL)
#define GPIOE_OSPEEDR    *(uint32_t *)(0x40021000UL + 0x08UL)
#define GPIOE_BSRR       *(uint32_t *)(0x40021000UL + 0x18UL)

#define GPIO_PIN_OUT_9   0x40000UL    // MODER9 = 01 (выход)
#define GPIO_OFF_9       0x200UL      // OTYPER9 = 0 (push-pull)
#define GPIO_PIN_Med_9   0x40000UL    // OSPEEDR9 = 01 (средняя скорость)
#define GPIO_PIN_RESET_9 0x2000000UL  // BR9 - выключить PE9

#define BIT_SET(REG, BIT)   ((REG) |= (BIT))
#define BIT_CLEAR(REG, BIT) ((REG) &= ~(BIT))
#define BIT_READ(REG, BIT)  ((REG) & (BIT))

// ===== Кнопки (CMSIS) =====
#define BUTTON_1  READ_BIT(GPIOG->IDR, GPIO_IDR_ID2)   // PG2
#define BUTTON_2  READ_BIT(GPIOD->IDR, GPIO_IDR_ID2)   // PD2
#define BUTTON_3  READ_BIT(GPIOG->IDR, GPIO_IDR_ID3)   // PG3

#define TIME_DELAY 10000

void GPIO_Init_Memory(void);
void GPIO_Init_With_Myself_Macros(void);
void GPIO_Init_CMSIS(void);
void GPIO_Init_CMSIS_LB1(void);

void delay(volatile uint32_t time);
void dop_zadanie(void);

#endif
