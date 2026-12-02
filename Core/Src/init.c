#include "init.h"

/* Перевод общего пина PB3 в режим входа с pull-up (работа как кнопка 1) */
static void shared_as_input(void) {
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODE3);      /* 00 = вход */
    SET_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_0);      /* 01 = pull-up */
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_1);
}

/* Перевод общего пина PB3 в режим выхода push-pull (работа как светодиод 1) */
static void shared_as_output(void) {
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODE3);
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE3_0);      /* 01 = выход */
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_0);    /* подтяжка не нужна */
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_1);
}

void GPIO_Ini(void) {
    /* Тактирование портов A и B */
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN);

    /* LED2 (PA5), LED3 (PA6), LED4 (PA7) — выходы, push-pull и low speed из reset state */
    SET_BIT(GPIOA->MODER, GPIO_MODER_MODE5_0);
    SET_BIT(GPIOA->MODER, GPIO_MODER_MODE6_0);
    SET_BIT(GPIOA->MODER, GPIO_MODER_MODE7_0);

    /* BTN2 (PB4) — вход с pull-up */
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODE4);
    SET_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD4_0);
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD4_1);

    /* PB3 на старте — кнопка 1 (вход с pull-up), светодиод 1 погашен */
    shared_as_input();
}

void led_on(uint8_t num) {
    switch (num) {
    case 1:  shared_as_output();
             WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS3);  break;
    case 2:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS5);  break;
    case 3:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS6);  break;
    case 4:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS7);  break;
    default: break;
    }
}

void led_off(uint8_t num) {
    switch (num) {
    case 1:  WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BR3);
             shared_as_input();                      break;
    case 2:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BR5);  break;
    case 3:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BR6);  break;
    case 4:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BR7);  break;
    default: break;
    }
}

uint8_t btn_pressed(uint8_t num) {
    if (num == 1) {
        /* Пока PB3 настроен на выход, кнопка 1 физически недоступна */
        if (READ_BIT(GPIOB->MODER, GPIO_MODER_MODE3) != 0u) {
            return 0u;
        }
        /* Нажатие прижимает пин к земле: активный уровень 0 */
        return (READ_BIT(GPIOB->IDR, GPIO_IDR_ID3) == 0) ? 1 : 0;
    }
    if (num == 2) {
        return (READ_BIT(GPIOB->IDR, GPIO_IDR_ID4) == 0) ? 1 : 0;
    }
    return 0u;
}

void delay_ms(uint32_t ms) {
    while (ms--) {
        uint32_t tick = 4000;   /* ~1 мс на 16 МГц (HSI) */
        while (tick--) { }
    }
}
