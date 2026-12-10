#include "init.h"

/* ============================================================================
 *  init.c  -  ВАРИАНТ 2: СОБСТВЕННЫЕ МАКРОСЫ
 * ============================================================================
 *  Всё то же, что в варианте 1, но вместо чисел-адресов - понятные имена
 *  из init.h (GPIOB_MODER, SET_BIT, MODE_OUT и т.д.). Читать намного проще.
 * ========================================================================== */

static uint8_t btn2_idle;   /* какой уровень на PF15, когда кнопка 2 НЕ нажата (0 или 1) */

/* ----------------------------------------------------------------------------
 *  GPIO_Ini - настройка ножек. Вызывается один раз при старте.
 * -------------------------------------------------------------------------- */
void GPIO_Ini(void)
{
    /* --- Шаг 1. Включаем питание портов B, C, F. Без этого порты "спят". --- */
    SET_BIT(RCC_AHB1ENR, RCC_GPIOBEN | RCC_GPIOCEN | RCC_GPIOFEN);

    /* --- Шаг 2. Порт B: ножки светодиодов 1, 2, 3 делаем ВЫХОДАМИ. ---
     * Сначала стираем старый режим (CLEAR_BIT), потом ставим "выход" (SET_BIT). */
    CLEAR_BIT(GPIOB_MODER, MODE_MASK(LED1_PIN) | MODE_MASK(LED2_PIN) | MODE_MASK(LED3_PIN));
    SET_BIT(GPIOB_MODER,   MODE_OUT(LED1_PIN)  | MODE_OUT(LED2_PIN)  | MODE_OUT(LED3_PIN));
    CLEAR_BIT(GPIOB_OTYPER, PIN_BIT(LED1_PIN)  | PIN_BIT(LED2_PIN)   | PIN_BIT(LED3_PIN));   /* обычный выход */

    /* --- Шаг 3. Порт F: ножки светодиодов 4, 5, 6 - тоже выходы. --- */
    CLEAR_BIT(GPIOF_MODER, MODE_MASK(LED4_PIN) | MODE_MASK(LED5_PIN) | MODE_MASK(LED6_PIN));
    SET_BIT(GPIOF_MODER,   MODE_OUT(LED4_PIN)  | MODE_OUT(LED5_PIN)  | MODE_OUT(LED6_PIN));
    CLEAR_BIT(GPIOF_OTYPER, PIN_BIT(LED4_PIN)  | PIN_BIT(LED5_PIN)   | PIN_BIT(LED6_PIN));

    /* --- Шаг 4. Ножка PF15 (кнопка 2) - ВХОД с подтяжкой к земле. --- */
    CLEAR_BIT(GPIOF_MODER, MODE_MASK(BTN2_PIN));     /* режим: вход      */
    CLEAR_BIT(GPIOF_PUPDR, MODE_MASK(BTN2_PIN));     /* стираем подтяжку */
    SET_BIT(GPIOF_PUPDR,   PUPD_DOWN(BTN2_PIN));     /* подтяжка к земле */

    /* Кнопка 1 (PC13) ничего не требует: ножки по умолчанию - входы. */

    /* --- Шаг 5. Запоминаем, какой уровень на кнопке 2, когда её НЕ нажимают. ---
     * Бывают кнопки, которые при нажатии дают 1, и такие, что дают 0.
     * Мы смотрим при старте (кнопку при включении НЕ нажимать!) и запоминаем. */
    delay_ms(50);
    if (READ_BIT(GPIOF_IDR, PIN_BIT(BTN2_PIN))) btn2_idle = 1;
    else                                         btn2_idle = 0;
}

/* ----------------------------------------------------------------------------
 *  Btn1_Pressed - нажата ли кнопка 1? (синяя на плате, при нажатии на ножке 1)
 * -------------------------------------------------------------------------- */
uint8_t Btn1_Pressed(void)
{
    if (READ_BIT(GPIOC_IDR, PIN_BIT(BTN1_PIN))) return 1;
    return 0;
}

/* ----------------------------------------------------------------------------
 *  Btn2_Pressed - нажата ли кнопка 2?
 *  Нажата, если сейчас на ножке НЕ тот уровень, который был в покое.
 * -------------------------------------------------------------------------- */
uint8_t Btn2_Pressed(void)
{
    uint8_t level;

    if (READ_BIT(GPIOF_IDR, PIN_BIT(BTN2_PIN))) level = 1;
    else                                         level = 0;

    if (level != btn2_idle) return 1;
    return 0;
}

/* ----------------------------------------------------------------------------
 *  LED_Set - включить или выключить светодиод номер num.
 *  Используем регистр BSRR: BSRR_ON(N) включает ножку N, BSRR_OFF(N) выключает.
 * -------------------------------------------------------------------------- */
void LED_Set(uint8_t num, uint8_t state)
{
    if (num == 1)
    {
        if (state) GPIOB_BSRR = BSRR_ON(LED1_PIN);
        else       GPIOB_BSRR = BSRR_OFF(LED1_PIN);
    }
    else if (num == 2)
    {
        if (state) GPIOB_BSRR = BSRR_ON(LED2_PIN);
        else       GPIOB_BSRR = BSRR_OFF(LED2_PIN);
    }
    else if (num == 3)
    {
        if (state) GPIOB_BSRR = BSRR_ON(LED3_PIN);
        else       GPIOB_BSRR = BSRR_OFF(LED3_PIN);
    }
    else if (num == 4)
    {
        if (state) GPIOF_BSRR = BSRR_ON(LED4_PIN);
        else       GPIOF_BSRR = BSRR_OFF(LED4_PIN);
    }
    else if (num == 5)
    {
        if (state) GPIOF_BSRR = BSRR_ON(LED5_PIN);
        else       GPIOF_BSRR = BSRR_OFF(LED5_PIN);
    }
    else if (num == 6)
    {
        if (state) GPIOF_BSRR = BSRR_ON(LED6_PIN);
        else       GPIOF_BSRR = BSRR_OFF(LED6_PIN);
    }
}

/* ----------------------------------------------------------------------------
 *  LEDs_Show - включить первые count светодиодов, остальные выключить.
 *  Пример: LEDs_Show(3) - горят светодиоды 1, 2, 3; светодиоды 4, 5, 6 погашены.
 * -------------------------------------------------------------------------- */
void LEDs_Show(uint8_t count)
{
    uint8_t i;

    for (i = 1; i <= LED_COUNT; i++)
    {
        if (i <= count) LED_Set(i, 1);
        else            LED_Set(i, 0);
    }
}

/* ----------------------------------------------------------------------------
 *  delay_ms - простая пауза: цикл, который крутится вхолостую.
 *  После включения микроконтроллер работает на частоте 16 МГц, поэтому
 *  на 1 мс нужно примерно 1600 оборотов. Время приблизительное.
 * -------------------------------------------------------------------------- */
void delay_ms(uint32_t ms)
{
    volatile uint32_t i;

    for (i = 0; i < ms * 1600UL; i++)
    {
        __asm__ volatile ("nop");     /* "ничего не делать" */
    }
}
