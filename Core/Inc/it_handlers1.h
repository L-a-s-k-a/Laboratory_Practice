#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init1.h"

#define DEBOUNCE_MS     30U     // Время гашения дребезга
#define HOLD_2S_MS      2000U   // Порог удержания для 2-й функции
#define HOLD_4S_MS      4000U   // Порог удержания для 3-й функции

/* События кнопки (формируются при отпускании) */
#define BTN_EVENT_NONE     0U
#define BTN_EVENT_SHORT    1U   // < 2 с       -> 1 функция
#define BTN_EVENT_HOLD_2S  2U   // 2 с ... 4 с -> 2 функция
#define BTN_EVENT_HOLD_4S  3U   // >= 4 с      -> 3 функция

extern volatile uint32_t SysTickMs;   // Время с момента запуска, мс
extern volatile uint8_t  BtnEvent;    // Последнее событие кнопки
extern volatile uint8_t  BtnState;    // Текущее (отфильтрованное) состояние кнопки

void EXTI15_10_IRQHandler(void);
void SysTick_Handler(void);

#endif /* IT_HANDLERS_H */
