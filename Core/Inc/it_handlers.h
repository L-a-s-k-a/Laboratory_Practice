#ifndef IT_HANDLERS_H   
#define IT_HANDLERS_H

#include "init.h"       

#define DEBOUNCE_MS   30U     // Время гашения дребезга контактов кнопки 
#define HOLD_MS       2000U   // Порог удержания кнопки 2 сек

#define BTN_COUNT     2U      // Общее количество кнопок в схеме
#define BTN_1         0U      // Индекс кнопки 1 (PC13)
#define BTN_2         1U      // Индекс кнопки 2 (PF15)

// События кнопки 
#define BTN_EVENT_NONE   0U   // Событие отсутствует (кнопка не нажималась)
#define BTN_EVENT_SHORT  1U   // Короткое нажатие (длительность < 2 секунд)
#define BTN_EVENT_HOLD   2U   // Удержание (длительность >= 2 секунд)

extern volatile uint32_t SysTickMs;              // Глобальный счётчик миллисекунд с момента запуска (тикает в SysTick_Handler)
extern volatile uint8_t  BtnEvent[BTN_COUNT];    // Массив последних событий каждой кнопки (читается в main, сбрасывается после чтения)
extern volatile uint8_t  BtnState[BTN_COUNT];    // Массив текущих отфильтрованных состояний кнопок (0=отпущена, 1=нажата)

void EXTI15_10_IRQHandler(void); // Обработчик прерывания (обе кнопки)
void SysTick_Handler(void);      // Обработчик прерывания системного таймера (вызывается каждые 1 мс)

#endif /* IT_HANDLERS_H */