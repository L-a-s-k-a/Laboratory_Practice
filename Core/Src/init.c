#include "init.h"

void GPIO_Ini(void){
    /* Тактирование портов B, C, F */
    RCC_AHB1ENR |= RCC_GPIOB_EN | RCC_GPIOC_EN | RCC_GPIOF_EN;

    /* ===== GPIOB: светодиоды PB0, PB7, PB14 - ПРЯМОЕ ОБРАЩЕНИЕ К ПАМЯТИ ===== */
    *(volatile uint32_t*)(0x40020400UL + 0x00UL) |= 0x1UL | 0x4000UL | 0x10000000UL; /* MODER: выход */
    *(volatile uint32_t*)(0x40020400UL + 0x04UL) &= ~(0x1UL | 0x80UL | 0x4000UL);    /* OTYPER: Push-Pull */

    /* ===== GPIOF: светодиоды PF12..PF14 - СОБСТВЕННЫЕ ДИРЕКТИВЫ И МАКРОСЫ ===== */
    SET_BIT(GPIOF_MODER, GPIOF_MODE_PIN12_OUT | GPIOF_MODE_PIN13_OUT | GPIOF_MODE_PIN14_OUT);

    /* ===== Кнопка 2: PF15 - вход с подтяжкой к земле ===== */
    SET_BIT(GPIOF_PUPDR, GPIOF_PUPDR_PIN15_PD);

    /* ===== Кнопка 1: PC13 - вход (по умолчанию), внешняя стяжка R58 на плате ===== */
}

void LED_Set(uint8_t num, uint8_t state){
    switch(num){
        /* Порты B - прямое обращение к BSRR */
        case 1: *(volatile uint32_t*)(0x40020400UL + 0x18UL) = state ? (1UL << 0)  : (1UL << 16); break;
        case 2: *(volatile uint32_t*)(0x40020400UL + 0x18UL) = state ? (1UL << 7)  : (1UL << 23); break;
        case 3: *(volatile uint32_t*)(0x40020400UL + 0x18UL) = state ? (1UL << 14) : (1UL << 30); break;
        /* Порт F - собственные макросы */
        case 4: GPIOF_BSRR = state ? GPIOF_BSRR_PIN12_SET : GPIOF_BSRR_PIN12_RESET; break;
        case 5: GPIOF_BSRR = state ? GPIOF_BSRR_PIN13_SET : GPIOF_BSRR_PIN13_RESET; break;
        case 6: GPIOF_BSRR = state ? GPIOF_BSRR_PIN14_SET : GPIOF_BSRR_PIN14_RESET; break;
        default: break;
    }
}

void LEDs_Show(uint8_t count){
    for(uint8_t i = 1; i <= LED_COUNT; i++){
        LED_Set(i, (i <= count) ? 1 : 0);
    }
}

/* Грубая задержка (МК после сброса работает от HSI = 16 МГц) */
void delay_ms(uint32_t ms){
    for(volatile uint32_t i = 0; i < ms * 1600UL; i++){
        __asm__ volatile ("nop");
    }
}
