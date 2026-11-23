
#include "stm32f4xx.h"
#include "init.h"

void GPIO_Init(void)
{
// Тактирование портов A, C, F
RCC->AHB1ENR |= (1U << 0) |
(1U << 2) |
(1U << 5);

(void)RCC->AHB1ENR;

// Начальное состояние светодиодов: выкл.
GPIOA->BSRR = (1U << 19);
GPIOC->BSRR = (1U << 16) | (1U << 19);

// PA3 - выход
GPIOA->MODER &= ~(3U << 6);
GPIOA->MODER |=  (1U << 6);

// PC0, PC3 - выходы
GPIOC->MODER &= ~((3U << 0) | (3U << 6));
GPIOC->MODER |=  (1U << 0) | (1U << 6);

// Двухтактный выход
GPIOA->OTYPER &= ~(1U << 3);
GPIOC->OTYPER &= ~((1U << 0) | (1U << 3));

// Без подтяжки для светодиодов
GPIOA->PUPDR &= ~(3U << 6);
GPIOC->PUPDR &= ~((3U << 0) | (3U << 6));

// PF3, PF5 - входы
GPIOF->MODER &= ~((3U << 6) | (3U << 10));

// Внутренняя подтяжка кнопок к 3.3 В
GPIOF->PUPDR &= ~((3U << 6) | (3U << 10));
GPIOF->PUPDR |=  (1U << 6) | (1U << 10);
}
