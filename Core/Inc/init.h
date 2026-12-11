#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"

#define LED_COUNT 6

extern GPIO_TypeDef *LedPort[LED_COUNT];
extern const uint8_t LedPin[LED_COUNT];

void RCC_Ini(void);
void GPIO_Ini(void);
void EXTI_ITR_Ini(void);
void SysTick_Init(void);

#endif
