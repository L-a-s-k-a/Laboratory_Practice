#include "init.h"

void RCC_Ini(void)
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

    /* Настройка главного регистра RCC_CR (запуск HSE 8 МГц) */
    /* Примечание: если на вашей плате Nucleo не впаян кварц X3 и тактирование идёт
       от ST-LINK (MCO), замените CLEAR_BIT на SET_BIT для RCC_CR_HSEBYP перед HSEON */
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    /* Настройка PLL: HSE (8 МГц) / PLLM(4) = 2 МГц * PLLN(180) = 360 МГц / PLLP(2) = 180 МГц */
    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2); // PLLM = 4
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk,
               RCC_PLLCFGR_PLLN_2 | RCC_PLLCFGR_PLLN_4 |
               RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_7);            // PLLN = 180
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk);                  // PLLP = 2
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLQ_Msk, RCC_PLLCFGR_PLLQ_3); // PLLQ = 8 (45 МГц <= 48 МГц)

    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);

    /* Настройка задержки Flash-памяти (5 WS для 180 МГц при 2.7..3.6 В) ДО переключения на PLL */
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);

    /* Настройка предделителей шин AHB, APB1, APB2 и переключение SYSCLK на PLL */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);       // AHB  = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);     // APB1 = 45 МГц (макс. 45 МГц)
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);     // APB2 = 90 МГц (макс. 90 МГц)
    MODIFY_REG(RCC->CFGR, RCC_CFGR_MCO2PRE, RCC_CFGR_MCO2PRE_Msk);  // MCO2 (PC9) / 5 = 36 МГц
    CLEAR_BIT(RCC->CFGR, RCC_CFGR_MCO2);                            // На MCO2 подаётся SYSCLK

    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

void GPIO_Ini(void)
{
    /* Включение тактирования портов GPIOB (светодиоды) и GPIOC (кнопка) */
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN);

    /* Настройка пинов PB0, PB1, PB2, PB7, PB14, PB15 на выход (Output mode = 01) */
    CLEAR_BIT(GPIOB->MODER,
              GPIO_MODER_MODE0_0  | GPIO_MODER_MODE0_1  |
              GPIO_MODER_MODE1_0  | GPIO_MODER_MODE1_1  |
              GPIO_MODER_MODE2_0  | GPIO_MODER_MODE2_1  |
              GPIO_MODER_MODE7_0  | GPIO_MODER_MODE7_1  |
              GPIO_MODER_MODE14_0 | GPIO_MODER_MODE14_1 |
              GPIO_MODER_MODE15_0 | GPIO_MODER_MODE15_1);
    SET_BIT(GPIOB->MODER,
            GPIO_MODER_MODE0_0  | GPIO_MODER_MODE1_0  |
            GPIO_MODER_MODE2_0  | GPIO_MODER_MODE7_0  |
            GPIO_MODER_MODE14_0 | GPIO_MODER_MODE15_0);

    /* Тип выхода: Push-Pull (0) */
    CLEAR_BIT(GPIOB->OTYPER,
              GPIO_OTYPER_OT_0  | GPIO_OTYPER_OT_1  |
              GPIO_OTYPER_OT_2  | GPIO_OTYPER_OT_7  |
              GPIO_OTYPER_OT_14 | GPIO_OTYPER_OT_15);

    /* Скорость работы: средняя (Medium speed = 01) */
    CLEAR_BIT(GPIOB->OSPEEDR,
              GPIO_OSPEEDER_OSPEEDR0_0  | GPIO_OSPEEDER_OSPEEDR0_1  |
              GPIO_OSPEEDER_OSPEEDR1_0  | GPIO_OSPEEDER_OSPEEDR1_1  |
              GPIO_OSPEEDER_OSPEEDR2_0  | GPIO_OSPEEDER_OSPEEDR2_1  |
              GPIO_OSPEEDER_OSPEEDR7_0  | GPIO_OSPEEDER_OSPEEDR7_1  |
              GPIO_OSPEEDER_OSPEEDR14_0 | GPIO_OSPEEDER_OSPEEDR14_1 |
              GPIO_OSPEEDER_OSPEEDR15_0 | GPIO_OSPEEDER_OSPEEDR15_1);
    SET_BIT(GPIOB->OSPEEDR,
            GPIO_OSPEEDER_OSPEEDR0_0  | GPIO_OSPEEDER_OSPEEDR1_0  |
            GPIO_OSPEEDER_OSPEEDR2_0  | GPIO_OSPEEDER_OSPEEDR7_0  |
            GPIO_OSPEEDER_OSPEEDR14_0 | GPIO_OSPEEDER_OSPEEDR15_0);

    /* Отключение подтяжки/стяжки (No PU/PD = 00) для светодиодов */
    CLEAR_BIT(GPIOB->PUPDR,
              GPIO_PUPDR_PUPD0_0  | GPIO_PUPDR_PUPD0_1  |
              GPIO_PUPDR_PUPD1_0  | GPIO_PUPDR_PUPD1_1  |
              GPIO_PUPDR_PUPD2_0  | GPIO_PUPDR_PUPD2_1  |
              GPIO_PUPDR_PUPD7_0  | GPIO_PUPDR_PUPD7_1  |
              GPIO_PUPDR_PUPD14_0 | GPIO_PUPDR_PUPD14_1 |
              GPIO_PUPDR_PUPD15_0 | GPIO_PUPDR_PUPD15_1);

    /* Изначально гасим все 6 светодиодов */
    SET_BIT(GPIOB->BSRR,
            GPIO_BSRR_BR0  | GPIO_BSRR_BR1  | GPIO_BSRR_BR2 |
            GPIO_BSRR_BR7  | GPIO_BSRR_BR14 | GPIO_BSRR_BR15);

    /* Настройка пина PC13 (встроенная кнопка) на вход со стяжкой Pull-down (10) */
    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODE13_0 | GPIO_MODER_MODE13_1);
    CLEAR_BIT(GPIOC->PUPDR, GPIO_PUPDR_PUPD13_0 | GPIO_PUPDR_PUPD13_1);
    SET_BIT(GPIOC->PUPDR, GPIO_PUPDR_PUPD13_1);
}

void EXTI_ITR_Ini(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN); // Тактирование SYSCFG

    /* Подключение линии EXTI13 к порту PC13 */
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC);

    /* Разрешение прерывания на 13-й линии по обоим фронтам (нажатие и отпускание) */
    SET_BIT(EXTI->IMR, EXTI_IMR_MR13);
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13); // Нарастающий фронт (нажатие)
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR13); // Спадающий фронт (отпускание)

    /* Настройка приоритета и включение вектора прерывания в NVIC */
    NVIC_SetPriority(EXTI15_10_IRQn,
                     NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void SysTick_Init(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);     // Отключаем счётчик на время настройки
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);      // Разрешаем прерывание SysTick
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);    // Тактирование от AHB (180 МГц)

    /* Период 1 мс (1 кГц): 180 000 000 / 1 000 - 1 = 179 999 */
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk,
               179999U << SysTick_LOAD_RELOAD_Pos);
    CLEAR_REG(SysTick->VAL);                               // Сброс текущего значения и COUNTFLAG

    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);       // Включаем системный таймер
}