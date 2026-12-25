#include "init.h"

void RCC_Init(void)
{
    /* Предварительная очистка регистров RCC */
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    CLEAR_REG(RCC->CFGR);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    /* Запуск внешнего кварцевого резонатора HSE (8 МГц) */
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    /* Настройка PLL: 8 МГц / 4 * 180 / 2 = 180 МГц */
    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk,
               RCC_PLLCFGR_PLLN_2 | RCC_PLLCFGR_PLLN_4 | RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_7);
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk);
    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);

    /* Задержка Flash (5 WS для 180 МГц при 3.3 В) и переключение SYSCLK на PLL */
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);
}

void GPIO_Ini(void)
{
    /* Включение тактирования портов GPIOA, GPIOD, GPIOE, GPIOF */
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIODEN |
                          RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN);

    /* PA5, PA6, PA7 -> Выход Push-Pull (LED 6, LED 5, LED 4) */
    MODIFY_REG(GPIOA->MODER, (0x3UL << 10U) | (0x3UL << 12U) | (0x3UL << 14U),
                             (0x1UL << 10U) | (0x1UL << 12U) | (0x1UL << 14U));
    CLEAR_BIT(GPIOA->OTYPER, (0x1UL << 5U) | (0x1UL << 6U) | (0x1UL << 7U));
    CLEAR_BIT(GPIOA->PUPDR, (0x3UL << 10U) | (0x3UL << 12U) | (0x3UL << 14U));

    /* PD14, PD15 -> Выход Push-Pull (LED 3, LED 2) */
    MODIFY_REG(GPIOD->MODER, (0x3UL << 28U) | (0x3UL << 30U),
                             (0x1UL << 28U) | (0x1UL << 30U));
    CLEAR_BIT(GPIOD->OTYPER, (0x1UL << 14U) | (0x1UL << 15U));
    CLEAR_BIT(GPIOD->PUPDR, (0x3UL << 28U) | (0x3UL << 30U));

    /* PE11 -> Выход Push-Pull (LED 1) */
    MODIFY_REG(GPIOE->MODER, (0x3UL << 22U), (0x1UL << 22U));
    CLEAR_BIT(GPIOE->OTYPER, (0x1UL << 11U));
    CLEAR_BIT(GPIOE->PUPDR, (0x3UL << 22U));

    /* PE13 -> Вход с подтяжкой Pull-down (Кнопка 1) */
    CLEAR_BIT(GPIOE->MODER, (0x3UL << 26U));
    MODIFY_REG(GPIOE->PUPDR, (0x3UL << 26U), (0x2UL << 26U));

    /* PF14 -> Вход с подтяжкой Pull-down (Кнопка 2) */
    CLEAR_BIT(GPIOF->MODER, (0x3UL << 28U));
    MODIFY_REG(GPIOF->PUPDR, (0x3UL << 28U), (0x2UL << 28U));
}

void EXTI_ITR_Ini(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);

    /* EXTI13 -> PE13 (порт E = 0x4), EXTI14 -> PF14 (порт F = 0x5) */
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk | SYSCFG_EXTICR4_EXTI14_Msk,
                                  SYSCFG_EXTICR4_EXTI13_PE | SYSCFG_EXTICR4_EXTI14_PF);

    /* Разрешаем линии 13 и 14 по нарастающему (нажатие) и спадающему (отпускание) фронтам */
    SET_BIT(EXTI->IMR, EXTI_IMR_MR13 | EXTI_IMR_MR14);
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13 | EXTI_RTSR_TR14);
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR13 | EXTI_FTSR_TR14);

    NVIC_SetPriority(EXTI15_10_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void SysTick_Init(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk, 179999UL << SysTick_LOAD_RELOAD_Pos);
    MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk, 0UL);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
}