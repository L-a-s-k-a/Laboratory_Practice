#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"
#include "stm32f429xx.h"

void SystemClock_Config(void);
void GPIO_Config(void);
void EXTI_Config(void);
void SysTick_Config_1ms(void);

#endif 
