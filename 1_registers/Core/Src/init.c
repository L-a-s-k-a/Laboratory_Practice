#include "init.h"

static uint8_t btn2_idle;   /* какой уровень на PF15, когда кнопка 2 НЕ нажата (0 или 1) */

void GPIO_Ini(void)
{
    *(volatile uint32_t*)0x40023830UL |= (1UL << 1) | (1UL << 2) | (1UL << 5);

    *(volatile uint32_t*)0x40020400UL &= ~((3UL << 0) | (3UL << 14) | (3UL << 28));
    *(volatile uint32_t*)0x40020400UL |=  ((1UL << 0) | (1UL << 14) | (1UL << 28));

    /* --- Шаг 3. Порт F: ножки 12, 13, 14 - тоже выходы (светодиоды). --- */
    *(volatile uint32_t*)0x40021400UL &= ~((3UL << 24) | (3UL << 26) | (3UL << 28));
    *(volatile uint32_t*)0x40021400UL |=  ((1UL << 24) | (1UL << 26) | (1UL << 28));

    /* --- Шаг 4. Ножка PF15 (кнопка 2) - ВХОД (00) с подтяжкой к земле (10). --- */
    *(volatile uint32_t*)0x40021400UL &= ~(3UL << 30);      /* режим: вход      */
    *(volatile uint32_t*)0x4002140CUL &= ~(3UL << 30);      /* стираем подтяжку */
    *(volatile uint32_t*)0x4002140CUL |=  (2UL << 30);      /* подтяжка к земле */

    /* Кнопка 1 (PC13) ничего не требует: ножки по умолчанию - входы. */

    delay_ms(50);
    btn2_idle = (uint8_t)((*(volatile uint32_t*)0x40021410UL >> 15) & 1UL);
}

uint8_t Btn1_Pressed(void)
{
    return (uint8_t)((*(volatile uint32_t*)0x40020810UL >> 13) & 1UL);
}

uint8_t Btn2_Pressed(void)
{
    uint8_t level = (uint8_t)((*(volatile uint32_t*)0x40021410UL >> 15) & 1UL);

    if (level != btn2_idle)
    {
        return 1;
    }
    return 0;
}

void LED_Set(uint8_t num, uint8_t state)
{
    if (num == 1)      /* PB0  */
    {
        if (state) *(volatile uint32_t*)0x40020418UL = (1UL << 0);
        else       *(volatile uint32_t*)0x40020418UL = (1UL << 16);
    }
    else if (num == 2) /* PB7  */
    {
        if (state) *(volatile uint32_t*)0x40020418UL = (1UL << 7);
        else       *(volatile uint32_t*)0x40020418UL = (1UL << 23);
    }
    else if (num == 3) /* PB14 */
    {
        if (state) *(volatile uint32_t*)0x40020418UL = (1UL << 14);
        else       *(volatile uint32_t*)0x40020418UL = (1UL << 30);
    }
    else if (num == 4) /* PF12 (BSRR порта F - адрес 0x40021418) */
    {
        if (state) *(volatile uint32_t*)0x40021418UL = (1UL << 12);
        else       *(volatile uint32_t*)0x40021418UL = (1UL << 28);
    }
    else if (num == 5) /* PF13 */
    {
        if (state) *(volatile uint32_t*)0x40021418UL = (1UL << 13);
        else       *(volatile uint32_t*)0x40021418UL = (1UL << 29);
    }
    else if (num == 6) /* PF14 */
    {
        if (state) *(volatile uint32_t*)0x40021418UL = (1UL << 14);
        else       *(volatile uint32_t*)0x40021418UL = (1UL << 30);
    }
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
        __asm__ volatile ("nop");     /* "ничего не делать" */
    }
}
