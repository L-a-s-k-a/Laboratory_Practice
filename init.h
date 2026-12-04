#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"
#include "stm32f446xx.h"

extern volatile uint32_t global_tick_count;   // 1 тик = 1 мс
#define HOLD_MS 2000   // порог переключения режима, мс

void __RCC_Config(void);
void __GPIO_Config(void);
void __ITR_Config(void);
void SysTick_Init_Config(void);

#endif