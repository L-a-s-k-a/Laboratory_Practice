#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define DELAY_BUTTON_FILTER 50U   // Время антидребезга кнопки, мс
#define HOLD_2S_TIME        2000U // Порог 2-й функции (2 секунды), мс
#define HOLD_4S_TIME        4000U // Порог 3-й функции (4 секунды), мс

#define BTN_EVENT_NONE      0U    // Нет нового события
#define BTN_EVENT_SHORT     1U    // Кратковременное нажатие (< 2 с)
#define BTN_EVENT_HOLD_2S   2U    // Удержание 2..4 с
#define BTN_EVENT_HOLD_4S   3U    // Удержание >= 4 с

extern volatile uint16_t GlobalTickCount;
extern volatile uint8_t  BtnEvent;
extern volatile uint8_t  BtnState; // Состояние кнопки (0/1) для отладки в STMViewer

void EXTI15_10_IRQHandler(void);
void SysTick_Handler(void);
void User_Delay(uint32_t delay);

#endif /* IT_HANDLERS_H */