#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"

extern uint32_t sys_ticks;

extern uint8_t btn1_pressed;
extern uint8_t btn2_pressed;
extern uint8_t btn3_pressed;

extern uint32_t btn1_last_time;
extern uint32_t btn2_last_time;
extern uint32_t btn3_last_time;

void RCC_Init(void);
void GPIO_Init(void);
void EXTI_Init(void);
void SysTick_Init(void);

void Set_LED(uint8_t led_idx, uint8_t state);
void Clear_All_LEDs(void);

#endif 
