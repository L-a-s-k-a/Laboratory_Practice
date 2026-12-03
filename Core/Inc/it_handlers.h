#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h" // Подключаем базовые типы и регистры

// Прототипы функций-обработчиков прерываний
void SysTick_Handler(void);   
void EXTI15_10_IRQHandler(void);

#endif