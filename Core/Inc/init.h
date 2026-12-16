#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"

#define LED_COUNT 6

void RCC_Ini(void);
void GPIO_Ini(void);
void EXTI_ITR_Ini(void);
void SysTick_Init(void);
void LED_Set(uint8_t i, uint8_t state);

#endif
