#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define DELAY_BUTTON_FILTER 50U // Время защиты от дребезга контактов (мс)

void EXTI15_10_IRQHandler(void);
void SysTick_Handler(void);

#endif
