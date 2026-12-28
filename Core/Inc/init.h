
#include <stdint.h>
#include "stm32f4xx.h"

#define LED_COUNT 6

/// Описание. порт + номер пина
typedef struct {
    GPIO_TypeDef *port;
    uint8_t       pin;
} LedPin_t;

extern const LedPin_t Leds[LED_COUNT];

void RCC_Ini(void);
void GPIO_Ini(void);
void EXTI_ITR_Ini(void);
void SysTick_Init(void);

