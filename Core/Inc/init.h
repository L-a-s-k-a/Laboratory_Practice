#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h" // Подключение библиотеки CMSIS для STM32F4

// Прототипы функций инициализации
void RCC_Init(void);
void GPIO_Init(void);
void EXTI_Init(void);
void SysTick_Init(void);

#endif
