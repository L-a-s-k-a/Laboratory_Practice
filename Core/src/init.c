#include "init.h"

/**
 * @brief Настройка светодиодов PD12, PD13, PD14, PD15  помощью прямого обращения к памяти
 */
void __GPIO_Config_Memory(void){
    *(uint32_t *)(0x40023800UL + 0x30UL) |= 0x08UL;
    *(uint32_t *)(0x40020C00UL + 0x00UL) |= 0x01000000UL;
    *(uint32_t *)(0x40020C00UL + 0x00UL) |= 0x04000000UL;
    *(uint32_t *)(0x40020C00UL + 0x00UL) |= 0x10000000UL;
    *(uint32_t *)(0x40020C00UL + 0x00UL) |= 0x40000000UL;

    *(uint32_t *)(0x40020C00UL + 0x04UL) |= 0x0UL;

    *(uint32_t *)(0x40020C00UL + 0x08UL) &= ~0x03000000UL;
    *(uint32_t *)(0x40020C00UL + 0x08UL) &= ~0x0C000000UL;
    *(uint32_t *)(0x40020C00UL + 0x08UL) &= ~0x30000000UL;
    *(uint32_t *)(0x40020C00UL + 0x08UL) &= ~0xC0000000UL;

    *(uint32_t *)(0x40020C00UL + 0x0CUL) &= ~0xFF000000UL;

    *(uint32_t *)(0x40020C00UL + 0x18UL) = 0x10000000UL;
    *(uint32_t *)(0x40020C00UL + 0x18UL) = 0x20000000UL;
    *(uint32_t *)(0x40020C00UL + 0x18UL) = 0x40000000UL;
    *(uint32_t *)(0x40020C00UL + 0x18UL) = 0x80000000UL;

//    *(uint32_t *)(0x40020C00UL + 0x00UL) |= 0x01000000UL;   // PD12 mode - output
//    *(uint32_t *)(0x40020C00UL + 0x04UL) = 0x0UL;       // OTYPER clear
//    *(uint32_t *)(0x40020C00UL + 0x08UL) &= ~0x03000000UL;   // PD12 OSPEEDR clear
//    *(uint32_t *)(0x40020C00UL + 0x18UL) |= 0x10000000UL; // PD12 reset
}

/**
 * @brief Настройка светодиодов PE10, P11 с помощью собственных директив и макросов
 */
void __GPIO_Config_Def(void){
    RCC_AHB1ENR |= RCC_AHB1ENR_GPIOEEN + RCC_AHB1ENR_GPIOCEN + RCC_AHB1ENR_GPIODEN;

    GPIOE_MODER |= GPIO_MODER_OUT10 +GPIO_MODER_OUT11;
    BIT_SET(GPIOE_BSRR, GPIO_BSRR_BR10);
    BIT_SET(GPIOE_BSRR, GPIO_BSRR_BR11);
    
    //RCC_AHB1ENR |= RCC_AHB1ENR_GPIODEN + RCC_AHB1ENR_GPIOCEN; // GPIOD + GPIOC clock enable

    //GPIOD_MODER |= GPIO_MODER_OUT13;
   //BIT_SET(GPIOВ_BSRR, GPIO_BSRR_BR13);
}

/**
 * @brief Настройка кнопок PC0, PC3 с помощью CMSIS
 */
void __GPIO_Config_CMSIS(void){
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);

    CLEAR_BIT(GPIOC->MODER,0x00000003UL);
    CLEAR_BIT(GPIOC->PUPDR,0x00000003UL);
    SET_BIT(GPIOC->PUPDR, 0x00000002UL);

    CLEAR_BIT(GPIOC->MODER,0x000000C0UL);
    CLEAR_BIT(GPIOC->PUPDR,0x000000C0UL);
    SET_BIT(GPIOC->PUPDR, 0x00000080UL);
}