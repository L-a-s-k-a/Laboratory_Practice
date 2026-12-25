#ifndef IT_HANDLERS_H
#define IT_HANDLERS_H

#include "init.h"

#define DEBOUNCE_MS      50U
#define LONG_PRESS_MS    2000U

/* Структура для хранения всего состояния светодиодов */
typedef struct {
    uint8_t count;          // Количество активных LED (0..6)
    uint8_t target;         // Выбранный LED для настройки (0..5)
    uint8_t freq_band[6];   // Диапазон частот (0..2) ДЛЯ КАЖДОГО LED
    uint8_t freq_idx[6];    // Индекс частоты (0..2) для каждого LED
    uint8_t state_mask;     // Битовая маска текущего состояния LED (биты 0..5)
} LED_State_t;

/* Структура для хранения состояния кнопки */
typedef struct {
    bool is_pressed;
    uint32_t press_start_ms;
    bool long_press_done;
    bool short_press_pending;
    uint32_t last_debounce_ms;
} Button_State_t;

/* Глобальные переменные, удобные для MCUViewer */
extern volatile uint32_t       system_time_ms;
extern volatile LED_State_t    leds;
extern volatile Button_State_t btn1;
extern volatile Button_State_t btn2;

void EXTI15_10_IRQHandler(void);
void SysTick_Handler(void);

#endif