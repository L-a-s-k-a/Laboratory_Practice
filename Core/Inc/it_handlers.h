#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define DELAY_BUTTON_FILTER 50
#define BTN2_HOLD_TIME      2000

uint32_t Tick_Get(void);
uint8_t Btn1Event_Take(void);
uint8_t Btn2ShortEvent_Take(void);
uint8_t Btn2HoldEvent_Take(void);

void SysTick_Handler(void);
void EXTI15_10_IRQHandler(void);

#endif
