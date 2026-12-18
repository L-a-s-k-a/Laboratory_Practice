#ifndef INIT_H
#define INIT_H
#include <stdint.h>
#include <stdbool.h>
#define LED_COUNT 6u
#define BUTTON_COUNT 2u
#define BUTTON_ACTIVE_LOW 1u /* 1: кнопка замыкается на GND; 0: на 3.3 В */
#define LED_ACTIVE_HIGH 1u   /* 1: светодиод включается высоким уровнем */
void hardware_init(void);
void timers_start(void);
bool button_read(uint32_t index);
void led_write(uint32_t index, bool on);
bool timer2_take_update(void);
bool timer3_take_update(void);
#endif
