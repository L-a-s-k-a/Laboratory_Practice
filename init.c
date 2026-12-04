#include "init.h"

void __RCC_Config(void){
    /* HSE: */
    RCC->CR |= RCC_CR_HSEBYP;
    RCC->CR |= RCC_CR_HSEON;
    while(!(RCC->CR & RCC_CR_HSERDY));
    RCC->CR |= RCC_CR_CSSON;

    /* PLL: 8/4=2 МГц *180=360 МГц /2=180 МГц */
    RCC->PLLCFGR = 0;
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLSRC_HSE;
    RCC->PLLCFGR |= (4u   << RCC_PLLCFGR_PLLM_Pos);
    RCC->PLLCFGR |= (180u << RCC_PLLCFGR_PLLN_Pos);
    RCC->PLLCFGR |= (0u   << RCC_PLLCFGR_PLLP_Pos);
    RCC->PLLCFGR |= (8u   << RCC_PLLCFGR_PLLQ_Pos);
    RCC->CR |= RCC_CR_PLLON;
    while(!(RCC->CR & RCC_CR_PLLRDY));

    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR |= PWR_CR_VOS;
    while(!(PWR->CSR & PWR_CSR_VOSRDY));
    PWR->CR |= PWR_CR_ODEN;
    while(!(PWR->CSR & PWR_CSR_ODRDY));
    PWR->CR |= PWR_CR_ODSWEN;
    while(!(PWR->CSR & PWR_CSR_ODSWRDY));

    FLASH->ACR |= FLASH_ACR_LATENCY_5WS;

    RCC->CFGR = 0;
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1;     // AHB  = 180
    RCC->CFGR |= RCC_CFGR_PPRE1_DIV4;    // APB1 = 45
    RCC->CFGR |= RCC_CFGR_PPRE2_DIV2;    // APB2 = 90
    RCC->CFGR |= RCC_CFGR_MCO2PRE;       // 111 = делитель /5
    RCC->CFGR &= ~RCC_CFGR_MCO2;         // 00  = на выход MCO2 идёт SYSCLK
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

void __GPIO_Config(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN;

    /* Светодиоды: D8=PA9, D9=PC7, D10=PB6, D11=PA7, D12=PA6, D14=PB9  */
    GPIOA->MODER |=  GPIO_MODER_MODER6_0 | GPIO_MODER_MODER7_0 | GPIO_MODER_MODER9_0;
    GPIOA->MODER &= ~(GPIO_MODER_MODER6_1 | GPIO_MODER_MODER7_1 | GPIO_MODER_MODER9_1);
    GPIOB->MODER |=  GPIO_MODER_MODER6_0 | GPIO_MODER_MODER9_0;
    GPIOB->MODER &= ~(GPIO_MODER_MODER6_1 | GPIO_MODER_MODER9_1);
    GPIOC->MODER |=  GPIO_MODER_MODER7_0;
    GPIOC->MODER &= ~GPIO_MODER_MODER7_1;

    /* Донастройка пина PB9 push-pull, low speed, без подтяжки */
    GPIOB->OTYPER  &= ~(1u << 9);
    GPIOB->OSPEEDR &= ~(3u << (9*2));
    GPIOB->PUPDR   &= ~(3u << (9*2));

    /* Кнопки: D4=PB5, D5=PB4 -> вход с pull-up (нажата = 0) */
    GPIOB->MODER &= ~(GPIO_MODER_MODER5 | GPIO_MODER_MODER4);
    GPIOB->PUPDR &= ~(GPIO_PUPDR_PUPD5 | GPIO_PUPDR_PUPD4);
    GPIOB->PUPDR |=  GPIO_PUPDR_PUPD5_0 | GPIO_PUPDR_PUPD4_0;

    GPIOC->MODER   |=  GPIO_MODER_MODER9_1;
    GPIOC->MODER   &= ~GPIO_MODER_MODER9_0;
    GPIOC->OSPEEDR |=  GPIO_OSPEEDR_OSPEED9;
    GPIOC->AFR[1]  &= ~GPIO_AFRH_AFSEL9;
}

void __ITR_Config(void){
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    /* линии 4 и 5 -> порт B */
    SYSCFG->EXTICR[1] &= ~(SYSCFG_EXTICR2_EXTI4_Msk | SYSCFG_EXTICR2_EXTI5_Msk);
    SYSCFG->EXTICR[1] |=  SYSCFG_EXTICR2_EXTI4_PB | SYSCFG_EXTICR2_EXTI5_PB;

    EXTI->IMR  |= EXTI_IMR_IM4 | EXTI_IMR_IM5;
    EXTI->RTSR |= EXTI_RTSR_TR4 | EXTI_RTSR_TR5;   // отпускание (0->1)
    EXTI->FTSR |= EXTI_FTSR_TR4 | EXTI_FTSR_TR5;   // нажатие (1->0)

    __NVIC_SetPriority(EXTI4_IRQn, 1);
    __NVIC_EnableIRQ(EXTI4_IRQn);
    __NVIC_SetPriority(EXTI9_5_IRQn, 1);
    __NVIC_EnableIRQ(EXTI9_5_IRQn);
}

void SysTick_Init_Config(void){
    SysTick->CTRL &= ~SysTick_CTRL_ENABLE_Msk;
    SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;   // AHB без деления
    SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;
    SysTick->LOAD  = (180000u - 1u) << SysTick_LOAD_RELOAD_Pos; 
    SysTick->VAL   = 0;
    SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;
}