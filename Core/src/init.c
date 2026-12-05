#include "init.h"

static volatile uint32_t ms_ticks = 0;
static uint32_t btn_idle_level = 0;




void Tick_1ms(void)
{
    volatile uint32_t i;
    for (i = 0; i < LOOPS_PER_MS; i++) { }
    ms_ticks++;
}

uint32_t millis(void)
{
    return ms_ticks;
}




void GPIO_Init(void)
{
    
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN |
                          RCC_AHB1ENR_GPIOBEN |
                          RCC_AHB1ENR_GPIOCEN);

    
    *(volatile uint32_t*)(0x40020400UL + 0x00UL) |= 0x00000001UL;

    
    MY_SET_BIT(LED2_MODER, LED2_MODE_OUT);

    
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE14_0);

   
    SET_BIT(GPIOA->MODER, GPIO_MODER_MODE3_0);

    
    volatile uint32_t i;
    for (i = 0; i < 20000; i++) { }
    btn_idle_level = READ_BIT(GPIOC->IDR, GPIO_IDR_ID13);
}




uint8_t BTN_IsPressed(void)
{
    return (READ_BIT(GPIOC->IDR, GPIO_IDR_ID13) != btn_idle_level) ? 1U : 0U;
}




void LED_Write(uint8_t mask)
{
    
    if (mask & 0x01U) {
        *(volatile uint32_t*)(0x40020400UL + 0x18UL) = 0x00000001UL;
    } else {
        *(volatile uint32_t*)(0x40020400UL + 0x18UL) = 0x00010000UL;
    }

    /* LED2 */
    if (mask & 0x02U) {
        LED2_BSRR = LED2_SET;
    } else {
        LED2_BSRR = LED2_RESET;
    }

    
    if (mask & 0x04U) {
        GPIOB->BSRR = GPIO_BSRR_BS14;
    } else {
        GPIOB->BSRR = GPIO_BSRR_BR14;
    }

    /* LED4 (PA3) */
    if (mask & 0x08U) {
        GPIOA->BSRR = GPIO_BSRR_BS3;
    } else {
        GPIOA->BSRR = GPIO_BSRR_BR3;
    }
}