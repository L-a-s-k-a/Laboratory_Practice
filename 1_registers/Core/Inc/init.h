#ifndef INIT_H
#define INIT_H

#include <stdint.h>      /* даёт типы uint8_t (число 0..255), uint32_t и т.п. */

#define LED_COUNT   6    /* всего светодиодов */

void    GPIO_Ini(void);                      /* настроить ножки - вызываем один раз в начале */
uint8_t Btn1_Pressed(void);                  /* кнопка 1 нажата? возвращает 1 (да) или 0 (нет) */
uint8_t Btn2_Pressed(void);                  /* кнопка 2 нажата? возвращает 1 (да) или 0 (нет) */
void    LED_Set(uint8_t num, uint8_t state); /* светодиод номер num (1..6): state 1 - включить, 0 - выключить */
void    LEDs_Show(uint8_t count);            /* включить первые count светодиодов, остальные выключить */
void    delay_ms(uint32_t ms);               /* подождать примерно ms миллисекунд */

#endif
