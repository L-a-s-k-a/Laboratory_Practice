#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

void App_Init(void);
void EXTI15_10_IRQHandler(void);
void SysTick_Handler(void);

#endif 
