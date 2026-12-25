#ifndef INIT_H
#define INIT_H

#ifndef STM32F429xx
#define STM32F429xx
#endif

#include "stm32f4xx.h"
#include "stm32f429xx.h"
#include <stdint.h>
#include <stdbool.h>

void RCC_Init(void);
void GPIO_Ini(void);
void EXTI_ITR_Ini(void);
void SysTick_Init(void);

#endif