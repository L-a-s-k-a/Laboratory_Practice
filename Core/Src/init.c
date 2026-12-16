#include "init.h"

static GPIO_TypeDef * const LedPort[LED_COUNT] = {GPIOG, GPIOG, GPIOF, GPIOE, GPIOF, GPIOE};
static const uint8_t LedPin[LED_COUNT] = {9, 14, 15, 13, 14, 11};

void RCC_Ini(void)
{
    CLEAR_REG(RCC->CFGR);
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while(READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    SET_BIT(RCC->CR, RCC_CR_HSEON); // Запуск HSE 8 МГц
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_HSE);
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE);
}

void GPIO_Ini(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOEEN |
                          RCC_AHB1ENR_GPIOFEN | RCC_AHB1ENR_GPIOGEN);

    for(uint8_t i = 0; i < LED_COUNT; i++){
        uint32_t sh = 2U * LedPin[i];
        MODIFY_REG(LedPort[i]->MODER, 3U << sh, 1U << sh);
        CLEAR_BIT(LedPort[i]->OTYPER, 1U << LedPin[i]);
        CLEAR_BIT(LedPort[i]->PUPDR, 3U << sh);
    }

    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODER13);
    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13, GPIO_PUPDR_PUPD13_1); // Кнопка 1: pull-down

    CLEAR_BIT(GPIOE->MODER, GPIO_MODER_MODER9);
    MODIFY_REG(GPIOE->PUPDR, GPIO_PUPDR_PUPD9, GPIO_PUPDR_PUPD9_0); // Кнопка 2: pull-up
}

void EXTI_ITR_Ini(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC);

    SET_BIT(EXTI->IMR, EXTI_IMR_MR13);
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13);
    CLEAR_BIT(EXTI->FTSR, EXTI_FTSR_TR13);

    NVIC_SetPriority(EXTI15_10_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0));
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void SysTick_Init(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk, 7999U << SysTick_LOAD_RELOAD_Pos); // 8 МГц / 8000 = 1 кГц
    MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk, 0U << SysTick_VAL_CURRENT_Pos);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
    NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
}

void LED_Set(uint8_t i, uint8_t state)
{
    if(i >= LED_COUNT) return;
    if(state) SET_BIT(LedPort[i]->BSRR, 1U << LedPin[i]);
    else SET_BIT(LedPort[i]->BSRR, 1U << (LedPin[i] + 16));
}
