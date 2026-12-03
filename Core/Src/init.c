#include "init.h"

void RCC_Ini(void)
{
    // 1. Предварительная очистка регистров RCC
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    CLEAR_REG(RCC->CFGR);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET)
    {
    }

    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET)
    {
    }

    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET)
    {
    }

    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    // 2. Запуск внешнего кварцевого резонатора HSE (8 МГц)
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET)
    {
    }
    SET_BIT(RCC->CR, RCC_CR_CSSON); // Включаем систему безопасности тактирования

    // 3. Настройка блока PLL для получения 180 МГц:
    // HSE (8 МГц) / PLLM (4) = 2 МГц -> * PLLN (180) = 360 МГц -> / PLLP (2) = 180 МГц
    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2); // PLLM = 4
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk,
               RCC_PLLCFGR_PLLN_2 | RCC_PLLCFGR_PLLN_4 | RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_7); // PLLN = 180
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk);                                                 // PLLP = 2
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLQ, RCC_PLLCFGR_PLLQ_3);                                // PLLQ = 8 (45 МГц <= 48 МГц)

    // Запуск PLL и ожидание готовности
    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET)
    {
    }

    // 4. Настройка задержки Flash-памяти (5 циклов ожидания для 180 МГц)
    // Выполняется до переключения системной частоты на PLL
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);

    // 5. Настройка предделителей шин AHB, APB1, APB2 и выхода MCO2 (PC9)
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);      // AHB  = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);    // APB1 = 45 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);    // APB2 = 90 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_MCO2PRE, RCC_CFGR_MCO2PRE_Msk); // MCO2 = SYSCLK / 5 = 36 МГц
    CLEAR_BIT(RCC->CFGR, RCC_CFGR_MCO2);                           // Источник MCO2 -> SYSCLK

    // 6. Переключение системного тактирования на PLL
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL)
    {
    }
}

void GPIO_Ini(void)
{
    // 1. Включение тактирования портов GPIOB, GPIOC и GPIOF
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOFEN);

    // 2. Светодиоды 1..3 на плате Nucleo-144 (PB0 - зеленый, PB7 - синий, PB14 - красный)
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODER0 | GPIO_MODER_MODER7 | GPIO_MODER_MODER14);
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODER0_0 | GPIO_MODER_MODER7_0 | GPIO_MODER_MODER14_0);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT_0 | GPIO_OTYPER_OT_7 | GPIO_OTYPER_OT_14);
    SET_BIT(GPIOB->OSPEEDR, GPIO_OSPEEDER_OSPEEDR0_0 | GPIO_OSPEEDER_OSPEEDR7_0 | GPIO_OSPEEDER_OSPEEDR14_0);
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD0 | GPIO_PUPDR_PUPD7 | GPIO_PUPDR_PUPD14);
    WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BR0 | GPIO_BSRR_BR7 | GPIO_BSRR_BR14); // Гасим при старте

    // 3. Внешние светодиоды 4..6 на порту F (PF7, PF8, PF9)
    CLEAR_BIT(GPIOF->MODER, GPIO_MODER_MODER7 | GPIO_MODER_MODER8 | GPIO_MODER_MODER9);
    SET_BIT(GPIOF->MODER, GPIO_MODER_MODER7_0 | GPIO_MODER_MODER8_0 | GPIO_MODER_MODER9_0);
    CLEAR_BIT(GPIOF->OTYPER, GPIO_OTYPER_OT_7 | GPIO_OTYPER_OT_8 | GPIO_OTYPER_OT_9);
    SET_BIT(GPIOF->OSPEEDR, GPIO_OSPEEDER_OSPEEDR7_0 | GPIO_OSPEEDER_OSPEEDR8_0 | GPIO_OSPEEDER_OSPEEDR9_0);
    CLEAR_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPD7 | GPIO_PUPDR_PUPD8 | GPIO_PUPDR_PUPD9);
    WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BR7 | GPIO_BSRR_BR8 | GPIO_BSRR_BR9); // Гасим при старте

    // 4. Внешние кнопки на макетке (PF0 - основная, PF1 - выбор светодиода) -> вход Pull-down
    CLEAR_BIT(GPIOF->MODER, GPIO_MODER_MODER0 | GPIO_MODER_MODER1);
    CLEAR_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPD0 | GPIO_PUPDR_PUPD1);
    SET_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPD0_1 | GPIO_PUPDR_PUPD1_1);

    // 5. Вывод тактовой частоты MCO2 на пин PC9 (для проверки осциллографом)
    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODER9);
    SET_BIT(GPIOC->MODER, GPIO_MODER_MODER9_1);            // Альтернативный режим
    SET_BIT(GPIOC->OSPEEDR, GPIO_OSPEEDER_OSPEEDR9);       // Максимальная скорость
    MODIFY_REG(GPIOC->AFR[1], GPIO_AFRH_AFSEL9_Msk, 0x0U); // AF0 -> MCO2
}

void EXTI_ITR_Ini(void)
{
    // Включение тактирования SYSCFG
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);

    // Подключение линий прерывания EXTI0 -> PF0 и EXTI1 -> PF1
    MODIFY_REG(SYSCFG->EXTICR[0],
               SYSCFG_EXTICR1_EXTI0_Msk | SYSCFG_EXTICR1_EXTI1_Msk,
               SYSCFG_EXTICR1_EXTI0_PF | SYSCFG_EXTICR1_EXTI1_PF);

    // Разрешение 0-й и 1-й линий прерывания только по переднему фронту (нажатие)
    // Отпускание подтверждается в SysTick с фильтрацией пропадания контакта
    SET_BIT(EXTI->IMR, EXTI_IMR_MR0 | EXTI_IMR_MR1);
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR0 | EXTI_RTSR_TR1);
    CLEAR_BIT(EXTI->FTSR, EXTI_FTSR_TR0 | EXTI_FTSR_TR1);

    // Установка приоритетов и включение прерываний EXTI0 и EXTI1 в NVIC
    NVIC_SetPriority(EXTI0_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    NVIC_EnableIRQ(EXTI0_IRQn);

    NVIC_SetPriority(EXTI1_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 1));
    NVIC_EnableIRQ(EXTI1_IRQn);
}

void SysTick_Init(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);  // Выключаем счетчик перед настройкой
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);   // Разрешаем прерывание SysTick
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk); // Тактирование от AHB (180 МГц)

    // 180 000 000 Гц / 180 000 = 1000 Гц -> прерывание каждую 1 мс
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk, 179999U << SysTick_LOAD_RELOAD_Pos);
    CLEAR_REG(SysTick->VAL); // Сброс текущего значения счетчика

    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk); // Запускаем счетчик
}

// Включение (state = 1) или выключение (state = 0) одного светодиода (номер от 1 до 6)
void LED_Set(uint8_t led_num, uint8_t state)
{
    switch (led_num)
    {
    case 1: // PB0 (зеленый на плате)
        if (state)
            WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS0);
        else
            WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BR0);
        break;

    case 2: // PB7 (синий на плате)
        if (state)
            WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS7);
        else
            WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BR7);
        break;

    case 3: // PB14 (красный на плате)
        if (state)
            WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS14);
        else
            WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BR14);
        break;

    case 4: // PF7 (внешний 1)
        if (state)
            WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BS7);
        else
            WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BR7);
        break;

    case 5: // PF8 (внешний 2)
        if (state)
            WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BS8);
        else
            WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BR8);
        break;

    case 6: // PF9 (внешний 3)
        if (state)
            WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BS9);
        else
            WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BR9);
        break;

    default:
        break;
    }
}
