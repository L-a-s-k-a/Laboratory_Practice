#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define DELAY_BUTTON_FILTER 50
#define BTN2_HOLD_TIME      2000

extern volatile uint32_t Tick;
extern volatile uint8_t  Btn1Event;
extern volatile uint8_t  Btn2Raw;
extern volatile uint8_t  Btn2ShortEvent;
extern volatile uint8_t  Btn2HoldEvent;

void SysTick_Handler(void);
void EXTI15_10_IRQHandler(void);

#endif
