#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"

/* Глобальный счетчик миллисекунд */
extern volatile uint32_t sys_ticks;

/* Флаги событий от кнопок (устанавливаются в прерываниях EXTI) */
extern volatile uint8_t btn1_pressed;
extern volatile uint8_t btn2_pressed;
extern volatile uint8_t btn3_pressed;

/* Функции инициализации согласно методическим указаниям */
void RCC_Init(void);
void GPIO_Init(void);
void EXTI_Init(void);
void SysTick_Init(void);

/* Функции управления светодиодами */
void Set_LED(uint8_t led_idx, uint8_t state);
void Clear_All_LEDs(void);

#endif /* INIT_H */
