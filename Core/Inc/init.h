#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"

void RCC_Ini(void);
void GPIO_Ini(void);
void EXTI_ITR_Ini(void);
void SysTick_Init(void);

void LED_Set(uint8_t led_num, uint8_t state);
void LED_Update(uint8_t active_count, uint8_t state);

#endif
