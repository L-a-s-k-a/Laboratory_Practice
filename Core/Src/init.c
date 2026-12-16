#include "init.h"

void led_write(unsigned index, bool on)
{
    switch (index) {
    case 0: // PA3: прямой доступ
        *(volatile uint32_t *)0x40020018UL = on ? (1U<<3) : (1U<<19);
        break;
    case 1: // PC0: свои макросы
        MY_C_BSRR = on ? 1U : (1U<<16);
        break;
    case 2: // PC3: CMSIS
        GPIOC->BSRR = on ? (1U<<3) : (1U<<19);
        break;
    }
}

void hardware_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOCEN |
                    RCC_AHB1ENR_GPIODEN;
    (void)RCC->AHB1ENR;
    for (unsigned i=0; i<3; ++i) led_write(i, false);

    // Push-pull, низкая скорость, без подтяжки
    GPIOA->OTYPER &= ~(1U<<3);
    GPIOC->OTYPER &= ~((1U<<3)|1U);
    GPIOA->OSPEEDR &= ~(3U<<6);
    GPIOC->OSPEEDR &= ~((3U<<6)|3U);
    GPIOA->PUPDR &= ~(3U<<6);
    GPIOC->PUPDR &= ~((3U<<6)|3U);

    // PA3: биты 7:6 младшего байта MODER
    volatile uint8_t *mode = (volatile uint8_t *)0x40020000UL;
    *mode = (*mode & 0x3FU) | 0x40U;
    MY_OUTPUT(MY_C_MODER, 0U);
    GPIOC->MODER = (GPIOC->MODER & ~GPIO_MODER_MODER3) | GPIO_MODER_MODER3_0;

    // PD6, PD7: входы с подтяжкой к питанию, кнопки на GND
    GPIOD->MODER &= ~((3U<<12)|(3U<<14));
    GPIOD->PUPDR = (GPIOD->PUPDR & ~((3U<<12)|(3U<<14))) |
                   (1U<<12) | (1U<<14);

    // Автономный проект CMSIS с system_stm32f4xx.c. SysTick без прерываний.
    SystemCoreClockUpdate();
    SysTick->LOAD = SystemCoreClock/1000U - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}
