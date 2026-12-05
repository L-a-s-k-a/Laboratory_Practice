#include "init1.h"

/*
 * Светодиоды:
 *  LED1 - PB0  (LD1, зелёный, на плате)
 *  LED2 - PB7  (LD2, синий,   на плате)
 *  LED3 - PB14 (LD3, красный, на плате)
 *  LED4 - PE9  (внешний, разъём CN10, D6)
 *  LED5 - PE11 (внешний, разъём CN10, D5)
 *  LED6 - PE13 (внешний, разъём CN10, D3)
 * Внешние светодиоды подключаются: пин -> резистор 330 Ом -> анод, катод -> GND.
 */
const Led_t Leds[LED_COUNT] = {
    {GPIOB, 0}, {GPIOB, 7}, {GPIOB, 14},
    {GPIOA, 5}, {GPIOA, 6}, {GPIOA, 7}
};

void Led_On(uint8_t index)  { Leds[index].port->BSRR = (1UL << Leds[index].pin); }
void Led_Off(uint8_t index) { Leds[index].port->BSRR = (1UL << (Leds[index].pin + 16U)); }

void Leds_AllOff(void)
{
    for (uint8_t i = 0; i < LED_COUNT; i++) Led_Off(i);
}

/* ===================== Тактирование: HSE 8 МГц -> PLL -> 180 МГц ===================== */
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

    /* Запуск HSE.
     * Примечание: если программа зависает на ожидании HSERDY, значит HSE подаётся
     * с MCO ST-LINK (а не с кварца) - тогда перед HSEON нужно установить HSEBYP. */
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    SET_BIT(RCC->CR, RCC_CR_CSSON);                       // Clock detector

    /* Питание ядра: Scale 1 (нужно для 180 МГц) */
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN);
    MODIFY_REG(PWR->CR, PWR_CR_VOS, PWR_CR_VOS);

    /* PLL: 8 МГц / M(4) = 2 МГц; * N(180) = 360 МГц (VCO); / P(2) = 180 МГц; / Q(8) = 45 МГц */
    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, 4U   << RCC_PLLCFGR_PLLM_Pos);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN, 180U << RCC_PLLCFGR_PLLN_Pos);
    CLEAR_BIT (RCC->PLLCFGR, RCC_PLLCFGR_PLLP);           // PLLP = 2
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLQ, 8U   << RCC_PLLCFGR_PLLQ_Pos);

    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);    // Ждём захвата PLL

    /* Over-drive (для частот выше 168 МГц, RM0090 п. 5.1.4) */
    SET_BIT(PWR->CR, PWR_CR_ODEN);
    while (READ_BIT(PWR->CSR, PWR_CSR_ODRDY) == RESET);
    SET_BIT(PWR->CR, PWR_CR_ODSWEN);
    while (READ_BIT(PWR->CSR, PWR_CSR_ODSWRDY) == RESET);

    /* Задержка Flash ставится ДО перехода на высокую частоту: 5 WS (Table 12 RM0090) */
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
    SET_BIT(FLASH->ACR, FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN);
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_5WS);

    /* Предделители шин */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE,  RCC_CFGR_HPRE_DIV1);   // AHB  = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);  // APB1 = 45 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);  // APB2 = 90 МГц

    /* Переключение SYSCLK на PLL */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

/* ===================== GPIO ===================== */
void GPIO_Ini(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN);
    (void)RCC->AHB1ENR;   // небольшая задержка после включения тактирования

    /* Все 6 пинов светодиодов: выход push-pull, средняя скорость, без подтяжек */
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        GPIO_TypeDef *p = Leds[i].port;
        uint8_t pin = Leds[i].pin;
        MODIFY_REG(p->MODER,   3UL << (pin * 2U), 1UL << (pin * 2U));  // 01 - Output
        CLEAR_BIT (p->OTYPER,  1UL << pin);                            // Push-pull
        MODIFY_REG(p->OSPEEDR, 3UL << (pin * 2U), 1UL << (pin * 2U));  // Medium speed
        CLEAR_BIT (p->PUPDR,   3UL << (pin * 2U));                     // No PU/PD
    }
    Leds_AllOff();

    /* PC13 - кнопка (USER, на плате): вход с подтяжкой к земле */
    CLEAR_BIT (GPIOC->MODER, GPIO_MODER_MODE13);
    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13, GPIO_PUPDR_PUPD13_1);
}

/* ===================== Внешнее прерывание кнопки PC13 ===================== */
void EXTI_ITR_Ini(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC); // EXTI13 <- PC13

    SET_BIT(EXTI->IMR,  EXTI_IMR_MR13);   // Разрешаем линию 13
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13);  // Нарастающий фронт (нажатие)
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR13);  // Спадающий фронт (отпускание) - нужен для замера удержания

    NVIC_SetPriority(EXTI15_10_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0));
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* ===================== SysTick: прерывание каждую 1 мс ===================== */
void SysTick_Init(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);                         // AHB без деления
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk,
               (180000UL - 1UL) << SysTick_LOAD_RELOAD_Pos);                    // 180 МГц / 180000 = 1 кГц
    MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk, 0UL);                     // Сброс счётчика и COUNTFLAG
    NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
}
