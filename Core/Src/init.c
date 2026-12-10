#include "init.h"

uint32_t sys_ticks = 0;

uint8_t btn1_pressed = 0;
uint8_t btn2_pressed = 0;
uint8_t btn3_pressed = 0;

uint32_t btn1_last_time = 0;
uint32_t btn2_last_time = 0;
uint32_t btn3_last_time = 0;


void RCC_Init(void) {
    
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    CLEAR_REG(RCC->CFGR);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);
    
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    SET_BIT(RCC->CR, RCC_CR_HSEBYP);
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2); // PLLM = 4
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk, (180U << RCC_PLLCFGR_PLLN_Pos)); // PLLN = 180
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk); // PLLP = 2

    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);

    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);

    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);   // AHB = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4); // APB1 = 45 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2); // APB2 = 90 МГц
}

void GPIO_Init(void) {
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN | 
                          RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN);

    MODIFY_REG(GPIOE->MODER,
               GPIO_MODER_MODER3_Msk | GPIO_MODER_MODER4_Msk |
               GPIO_MODER_MODER5_Msk | GPIO_MODER_MODER6_Msk,
               GPIO_MODER_MODER3_0 | GPIO_MODER_MODER4_0 |
               GPIO_MODER_MODER5_0 | GPIO_MODER_MODER6_0);

    MODIFY_REG(GPIOF->MODER,
               GPIO_MODER_MODER8_Msk | GPIO_MODER_MODER9_Msk,
               GPIO_MODER_MODER8_0 | GPIO_MODER_MODER9_0);

    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODER13_Msk);

    CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODER4_Msk | GPIO_MODER_MODER5_Msk);
    MODIFY_REG(GPIOD->PUPDR,
               GPIO_PUPDR_PUPD4_Msk | GPIO_PUPDR_PUPD5_Msk,
               GPIO_PUPDR_PUPD4_0 | GPIO_PUPDR_PUPD5_0);
}

void EXTI_Init(void) {
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);

    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC); // PC13 -> EXTI13
    MODIFY_REG(SYSCFG->EXTICR[1], SYSCFG_EXTICR2_EXTI4_Msk,  SYSCFG_EXTICR2_EXTI4_PD);  // PD4  -> EXTI4
    MODIFY_REG(SYSCFG->EXTICR[1], SYSCFG_EXTICR2_EXTI5_Msk,  SYSCFG_EXTICR2_EXTI5_PD);  // PD5  -> EXTI5

    SET_BIT(EXTI->IMR, EXTI_IMR_MR4 | EXTI_IMR_MR5 | EXTI_IMR_MR13);

    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13);
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR4 | EXTI_FTSR_TR5);

    NVIC_SetPriority(EXTI4_IRQn, 1);
    NVIC_EnableIRQ(EXTI4_IRQn);

    NVIC_SetPriority(EXTI9_5_IRQn, 1);
    NVIC_EnableIRQ(EXTI9_5_IRQn);

    NVIC_SetPriority(EXTI15_10_IRQn, 1);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void SysTick_Init(void) {
    SysTick->LOAD = 180000 - 1;
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | 
                    SysTick_CTRL_TICKINT_Msk   | 
                    SysTick_CTRL_ENABLE_Msk;
}

void SysTick_Handler(void) {
    sys_ticks++;
}

void EXTI4_IRQHandler(void) {
    if (READ_BIT(EXTI->PR, EXTI_PR_PR4)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR4);
        if ((sys_ticks - btn2_last_time > 150) && (READ_BIT(GPIOD->IDR, GPIO_IDR_ID4) == RESET)) {
            btn2_last_time = sys_ticks;
            btn2_pressed = 1;
        }
    }
}

void EXTI9_5_IRQHandler(void) {
    if (READ_BIT(EXTI->PR, EXTI_PR_PR5)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR5);
        if ((sys_ticks - btn3_last_time > 150) && (READ_BIT(GPIOD->IDR, GPIO_IDR_ID5) == RESET)) {
            btn3_last_time = sys_ticks;
            btn3_pressed = 1;
        }
    }
}

void EXTI15_10_IRQHandler(void) {
    if (READ_BIT(EXTI->PR, EXTI_PR_PR13)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR13);
        if ((sys_ticks - btn1_last_time > 150) && (READ_BIT(GPIOC->IDR, GPIO_IDR_ID13) != RESET)) {
            btn1_last_time = sys_ticks;
            btn1_pressed = 1;
        }
    }
}

void Set_LED(uint8_t led_idx, uint8_t state) {
    if (led_idx == 0) {
        uint32_t pin = (1U << 9); // PF9 (D63)
        GPIOF->BSRR = state ? pin : (pin << 16);
    } else if (led_idx < 5) {
        uint32_t pin = (1U << (led_idx + 2)); // PE3..PE6
        GPIOE->BSRR = state ? pin : (pin << 16);
    } else if (led_idx == 5) {
        uint32_t pin = (1U << 8); // PF8 (D62)
        GPIOF->BSRR = state ? pin : (pin << 16);
    }
}

void Clear_All_LEDs(void) {
    for (uint8_t i = 0; i < 6; i++) {
        Set_LED(i, 0);
    }
}
