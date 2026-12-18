#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"
#include <stdint.h>

/* --- Светодиоды на плате STM32F407G-DISC1 (порт D) --- */
#define LED_PORT            GPIOD
#define LED_GREEN_PIN       12U  // PD12 (Авто / Параметр 1)
#define LED_ORANGE_PIN      13U  // PD13 (Пропускной / Параметр 2)
#define LED_RED_PIN         14U  // PD14 (Выкл / Настройка)
#define LED_BLUE_PIN        15U  // PD15 (Ручной / Параметр 3)

/* --- Кнопки --- */
#define BTN_USER_PORT       GPIOA
#define BTN_USER_PIN        0U   // PA0  (Встроенная синяя B1, нажатие = 1)

#define BTN1_PORT           GPIOE
#define BTN1_PIN            11U  // PE11 (Внешняя кнопка 1)

#define BTN2_PORT           GPIOE
#define BTN2_PIN            13U  // PE13 (Внешняя кнопка 2)

#define BTN_EXT_ACTIVE_LOW  1U   // Подтверждено на Этапе 1: нажатие = 0 В

/* --- Сервопривод (TIM1_CH1 на PE9, AF1) --- */
#define SERVO_PORT          GPIOE
#define SERVO_PIN           9U

#define SERVO_PULSE_MIN     500U   // 0°
#define SERVO_PULSE_MAX     2500U  // 180°
#define SERVO_ANGLE_CLOSED  0U     // Положение «Ворота закрыты»
#define SERVO_ANGLE_OPEN    90U    // Положение «Ворота открыты»

/* --- Потенциометр (ADC1_IN1 на PA1) --- */
#define POT_PORT            GPIOA
#define POT_PIN             1U
#define POT_ADC_CHANNEL     1U   // PA1 аппаратно соответствует каналу ADC1_IN1

/* --- Прототипы функций разовой инициализации --- */
void RCC_Init(void);
void GPIO_Init(void);
void TIM6_Init(void);
void TIM1_Init(void);
void ADC1_Init(void);

#endif /* INIT_H */