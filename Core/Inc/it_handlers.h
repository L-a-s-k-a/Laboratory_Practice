#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define HOLD_TIME_2S 2000U // Порог удержания 2 секунды (мс)
#define HOLD_TIME_4S 4000U // Порог удержания 4 секунды (мс)

#define BTN_MIN_PRESS_MS 30U // Минимум 30 мс нажатия (отсекает случайные помехи)
#define BTN_RELEASE_MS 120U  // Кнопка должна быть отпущена 120 мс подряд (фильтр провалов контакта)
#define BTN_COOLDOWN_MS 150U // Защитная пауза после отпускания 150 мс (убирает двойные срабатывания)

void EXTI0_IRQHandler(void);
void EXTI1_IRQHandler(void);
void SysTick_Handler(void);

#endif
