#ifndef INIT_H
#define INIT_H

/* CMSIS: stdint.h подключается внутри stm32f429xx.h, отдельно не нужен */
#include "stm32f4xx.h"

/* Инициализация всех пинов варианта 7 */
void GPIO_Ini(void);

/* Управление светодиодами: 1 = PB3 (общий с кнопкой 1), 2 = PA5, 3 = PA6, 4 = PA7 */
void led_on(uint8_t num);
void led_off(uint8_t num);

/* Чтение кнопок: 1 = PB3 (кнопка 1), 2 = PB4 (кнопка 2); возвращает 1, если нажата */
uint8_t btn_pressed(uint8_t num);

/* Программная задержка, мс */
void delay_ms(uint32_t ms);

#endif /* INIT_H */