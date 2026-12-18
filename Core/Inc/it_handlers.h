#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define DELAY_BUTTON_FILTER 100  // Защита от дребезга контактов, мс
#define HOLD_TIME_2SEC      2000 // Время удержания 2-й кнопки (2 секунды = 2000 мс)

void EXTI0_IRQHandler(void);
void EXTI15_10_IRQHandler(void);
void SysTick_Handler(void);

#endif
