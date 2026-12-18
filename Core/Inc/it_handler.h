#ifndef IT_HANDLER_H
#define IT_HANDLER_H
#include "init.h"
/* Переменные для наблюдения в STMViewer. Номера LED и диапазона начинаются с 1. */
extern volatile uint32_t enabled_count, selected_led, frequency_range;
extern volatile uint32_t led_enabled[LED_COUNT], led_state[LED_COUNT];
extern volatile uint32_t led_frequency_x10[LED_COUNT];
extern volatile uint32_t button_pressed[BUTTON_COUNT], button_hold_ms[BUTTON_COUNT];
extern volatile uint32_t button_last_ms[BUTTON_COUNT], button_last_event[BUTTON_COUNT];
extern volatile uint32_t selected_frequency_x10;
/* Независимые каналы наблюдения STMViewer, все uint32_t. */
extern volatile uint32_t led1_state, led2_state, led3_state;
extern volatile uint32_t led4_state, led5_state, led6_state;
extern volatile uint32_t btn1_pressed, btn2_pressed;
extern volatile uint32_t btn1_hold_ms, btn2_hold_ms;
extern volatile uint32_t btn1_last_ms, btn2_last_ms;
void logic_init(void);
void buttons_tick(void);
void leds_tick(void);
void TIM2_IRQHandler(void);
void TIM3_IRQHandler(void);
#endif
