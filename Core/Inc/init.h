#ifndef LAB2_INIT_H
#define LAB2_INIT_H

#include <stdint.h>
#include "stm32f4xx.h"

enum { LED_COUNT = 6, BUTTON_COUNT = 3 };
enum { MODE_BUTTON, RATE_BUTTON, SELECT_BUTTON };

extern volatile uint32_t global_tick_count;
extern volatile uint8_t btn_mode;
extern volatile uint8_t btn_freq;
extern volatile uint8_t btn_select;

void RCC_Config(void);
void GPIO_Config(void);
void EXTI_Config(void);
uint32_t SysTick_Init_Config(void);
uint8_t Buttons_ReadPressed(uint32_t now);
void LED_WriteMask(uint8_t mask);

void SysTick_Handler(void);
void EXTI15_10_IRQHandler(void);

#endif
