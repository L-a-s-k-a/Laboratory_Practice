#include "init.h"

static GPIO_TypeDef * const led_port[LED_COUNT] = { GPIOB, GPIOB, GPIOB, GPIOF, GPIOF, GPIOF };
static const uint8_t        led_pin [LED_COUNT] = { 0,     7,     14,    12,    13,    14    };

#define BTN1_PIN   13    /* кнопка 1 - порт C, ножка 13 */
#define BTN2_PIN   15    /* кнопка 2 - порт F, ножка 15 */

static uint8_t btn2_idle;   /* какой уровень на PF15, когда кнопка 2 НЕ нажата (0 или 1) */

void GPIO_Ini(void)
{
    uint8_t i;

    /* --- Шаг 1. Включаем питание портов B, C, F. Без этого порты "спят". --- */
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOFEN);

    for (i = 0; i < LED_COUNT; i++)
    {
        MODIFY_REG(led_port[i]->MODER, 3UL << (led_pin[i] * 2), 1UL << (led_pin[i] * 2));
        CLEAR_BIT(led_port[i]->OTYPER, 1UL << led_pin[i]);        /* обычный выход */
    }

    /* --- Шаг 3. Ножка PF15 (кнопка 2) - ВХОД (00) с подтяжкой к земле (10). --- */
    MODIFY_REG(GPIOF->MODER, 3UL << (BTN2_PIN * 2), 0UL);                  /* режим: вход      */
    MODIFY_REG(GPIOF->PUPDR, 3UL << (BTN2_PIN * 2), 2UL << (BTN2_PIN * 2)); /* подтяжка к земле */

    /* Кнопка 1 (PC13) ничего не требует: ножки по умолчанию - входы. */

    delay_ms(50);
    if (READ_BIT(GPIOF->IDR, 1UL << BTN2_PIN)) btn2_idle = 1;
    else                                        btn2_idle = 0;
}

uint8_t Btn1_Pressed(void)
{
    if (READ_BIT(GPIOC->IDR, 1UL << BTN1_PIN)) return 1;
    return 0;
}

uint8_t Btn2_Pressed(void)
{
    uint8_t level;

    if (READ_BIT(GPIOF->IDR, 1UL << BTN2_PIN)) level = 1;
    else                                        level = 0;

    if (level != btn2_idle) return 1;
    return 0;
}

void LED_Set(uint8_t num, uint8_t state)
{
    GPIO_TypeDef *port;     /* порт этого светодиода */
    uint8_t pin;            /* номер ножки этого светодиода */

    if (num < 1 || num > LED_COUNT)     /* такого светодиода нет - ничего не делаем */
    {
        return;
    }

    port = led_port[num - 1];           /* в таблицах нумерация с нуля, поэтому num - 1 */
    pin  = led_pin[num - 1];

    if (state) WRITE_REG(port->BSRR, 1UL << pin);          /* включить  */
    else       WRITE_REG(port->BSRR, 1UL << (pin + 16));   /* выключить */
}

void LEDs_Show(uint8_t count)
{
    uint8_t i;

    for (i = 1; i <= LED_COUNT; i++)
    {
        if (i <= count) LED_Set(i, 1);
        else            LED_Set(i, 0);
    }
}

void delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    for (i = 0; i < ms * 1600UL; i++)
    {
        __NOP();                      /* "ничего не делать" */
    }
}
