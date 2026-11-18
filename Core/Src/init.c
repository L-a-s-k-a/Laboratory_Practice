#include "init.h"

/* 1. Инициализация через прямое обращение к памяти */
void ___init_with_mem(void) {
    /* Тактирование B, C, E */
    *(volatile uint32_t *)0x40023830UL |= (1UL << 1) | (1UL << 2) | (1UL << 4);

    /* PB0, PB7, PB14 -> Output (01) */
    *(volatile uint32_t *)0x40020400UL &= ~((3UL << 0) | (3UL << 14) | (3UL << 28));
    *(volatile uint32_t *)0x40020400UL |=  ((1UL << 0) | (1UL << 14) | (1UL << 28));

    /* PC13 -> Input (00) */
    *(volatile uint32_t *)0x40020800UL &= ~(3UL << 26);

    /* PE2, PE4, PE5 -> Input (00) + Pull-Up (01) */
    *(volatile uint32_t *)0x40021000UL &= ~((3UL << 4) | (3UL << 8) | (3UL << 10));
    *(volatile uint32_t *)0x4002100CUL &= ~((3UL << 4) | (3UL << 8) | (3UL << 10));
    *(volatile uint32_t *)0x4002100CUL |=  ((1UL << 4) | (1UL << 8) | (1UL << 10));
}

/* 2. Инициализация с помощью макросов */
void ___init_with_macro(void) {
    BIT_SET(MY_RCC_AHB1ENR, RCC_GPIOB | RCC_GPIOC | RCC_GPIOE);

    BIT_CLEAR(MY_GPIOB_MODER, (3UL << 0) | (3UL << 14) | (3UL << 28));
    BIT_SET(MY_GPIOB_MODER,   (1UL << 0) | (1UL << 14) | (1UL << 28));

    BIT_CLEAR(MY_GPIOC_MODER, (3UL << 26));

    BIT_CLEAR(MY_GPIOE_MODER, (3UL << 4) | (3UL << 8) | (3UL << 10));
    BIT_CLEAR(MY_GPIOE_PUPDR, (3UL << 4) | (3UL << 8) | (3UL << 10));
    BIT_SET(MY_GPIOE_PUPDR,   (1UL << 4) | (1UL << 8) | (1UL << 10));
}

/* 3. Инициализация через CMSIS */
void ___init_with_CMSIS(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOEEN;

    GPIOB->MODER &= ~(GPIO_MODER_MODER0 | GPIO_MODER_MODER7 | GPIO_MODER_MODER14);
    GPIOB->MODER |=  (GPIO_MODER_MODER0_0 | GPIO_MODER_MODER7_0 | GPIO_MODER_MODER14_0);

    GPIOC->MODER &= ~GPIO_MODER_MODER13;

    GPIOE->MODER &= ~(GPIO_MODER_MODER2 | GPIO_MODER_MODER4 | GPIO_MODER_MODER5);
    GPIOE->PUPDR &= ~(GPIO_PUPDR_PUPD2 | GPIO_PUPDR_PUPD4 | GPIO_PUPDR_PUPD5);
    GPIOE->PUPDR |=  (GPIO_PUPDR_PUPD2_0 | GPIO_PUPDR_PUPD4_0 | GPIO_PUPDR_PUPD5_0);
}
