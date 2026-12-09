#include "init.h"

volatile uint32_t sys_ticks = 0;

volatile uint8_t btn1_pressed = 0;
volatile uint8_t btn2_pressed = 0;
volatile uint8_t btn3_pressed = 0;

/* 1. Настройка системы тактирования на 180 МГц (Раздел 1.3 методички) */
void RCC_Init(void) {
    /* Предварительная очистка регистров RCC */
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    CLEAR_REG(RCC->CFGR);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);
    
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    /* Запуск внешнего кварцевого резонатора HSE (8 МГц на Nucleo) */
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    /* Настройка PLL: (8 МГц / 4) * 180 / 2 = 180 МГц */
    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2); // PLLM = 4
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk, (180U << RCC_PLLCFGR_PLLN_Pos)); // PLLN = 180
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk); // PLLP = 2

    /* Запуск PLL */
    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);

    /* Настройка задержки Flash памяти (5 циклов ожидания для 180 МГц) */
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);

    /* Выбор PLL в качестве SYSCLK и настройка делителей шин AHB, APB1, APB2 */
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);   // AHB = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4); // APB1 = 45 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2); // APB2 = 90 МГц
}

/* 2. Настройка портов ввода-вывода GPIO */
void GPIO_Init(void) {
    /* Включение тактирования портов C, D, E, G на шине AHB1 */
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIODEN | 
                          RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOGEN);

    /* Настройка светодиодов PE2..PE6 на выход (MODER = 01) */
    MODIFY_REG(GPIOE->MODER,
               GPIO_MODER_MODER2_Msk | GPIO_MODER_MODER3_Msk | GPIO_MODER_MODER4_Msk |
               GPIO_MODER_MODER5_Msk | GPIO_MODER_MODER6_Msk,
               GPIO_MODER_MODER2_0 | GPIO_MODER_MODER3_0 | GPIO_MODER_MODER4_0 |
               GPIO_MODER_MODER5_0 | GPIO_MODER_MODER6_0);

    /* Настройка светодиода PG2 на выход (MODER = 01) */
    MODIFY_REG(GPIOG->MODER, GPIO_MODER_MODER2_Msk, GPIO_MODER_MODER2_0);

    /* Кнопка 1: встроенная B1 (PC13) на вход (MODER = 00) */
    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODER13_Msk);

    /* Кнопки 2 и 3 (PD4, PD5) на вход (MODER = 00) с подтяжкой Pull-Up (PUPDR = 01) */
    CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODER4_Msk | GPIO_MODER_MODER5_Msk);
    MODIFY_REG(GPIOD->PUPDR,
               GPIO_PUPDR_PUPD4_Msk | GPIO_PUPDR_PUPD5_Msk,
               GPIO_PUPDR_PUPD4_0 | GPIO_PUPDR_PUPD5_0);
}

/* 3. Настройка контроллера внешних прерываний EXTI и NVIC (Раздел 2.4 методички) */
void EXTI_Init(void) {
    /* Включение тактирования SYSCFG на шине APB2 */
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);

    /* Привязка линий EXTI к соответствующим портам */
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC); // PC13 -> EXTI13
    MODIFY_REG(SYSCFG->EXTICR[1], SYSCFG_EXTICR2_EXTI4_Msk,  SYSCFG_EXTICR2_EXTI4_PD);  // PD4  -> EXTI4
    MODIFY_REG(SYSCFG->EXTICR[1], SYSCFG_EXTICR2_EXTI5_Msk,  SYSCFG_EXTICR2_EXTI5_PD);  // PD5  -> EXTI5

    /* Разрешение прерываний по линиям 4, 5, 13 */
    SET_BIT(EXTI->IMR, EXTI_IMR_MR4 | EXTI_IMR_MR5 | EXTI_IMR_MR13);

    /* Для PC13 (B1 на Nucleo) нажатие дает фронт (Rising), для PD4 и PD5 — спад (Falling) */
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13);
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR4 | EXTI_FTSR_TR5);

    /* Разрешение векторов прерываний в NVIC и установка приоритетов */
    NVIC_SetPriority(EXTI4_IRQn, 1);
    NVIC_EnableIRQ(EXTI4_IRQn);

    NVIC_SetPriority(EXTI9_5_IRQn, 1);
    NVIC_EnableIRQ(EXTI9_5_IRQn);

    NVIC_SetPriority(EXTI15_10_IRQn, 1);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/* 4. Настройка системного таймера SysTick на 1 мс при частоте 180 МГц (Раздел 3.3 методички) */
void SysTick_Init(void) {
    SysTick->LOAD = 180000 - 1; // 180 000 000 Гц / 1000 = 180 000 тактов на 1 мс
    SysTick->VAL  = 0;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | 
                    SysTick_CTRL_TICKINT_Msk   | 
                    SysTick_CTRL_ENABLE_Msk;
}

/* Обработчик прерывания системного таймера SysTick */
void SysTick_Handler(void) {
    sys_ticks++;
}

/* Обработчик прерывания Кнопки 2 (PD4 -> EXTI4) с защитой от дребезга */
void EXTI4_IRQHandler(void) {
    static uint32_t last_time = 0;
    if (READ_BIT(EXTI->PR, EXTI_PR_PR4)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR4); // Сброс флага прерывания записью 1
        if (sys_ticks - last_time > 50) { // Антидребезг 50 мс
            last_time = sys_ticks;
            btn2_pressed = 1;
        }
    }
}

/* Обработчик прерывания Кнопки 3 (PD5 -> EXTI5) с защитой от дребезга */
void EXTI9_5_IRQHandler(void) {
    static uint32_t last_time = 0;
    if (READ_BIT(EXTI->PR, EXTI_PR_PR5)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR5); // Сброс флага прерывания
        if (sys_ticks - last_time > 50) {
            last_time = sys_ticks;
            btn3_pressed = 1;
        }
    }
}

/* Обработчик прерывания Кнопки 1 (PC13 -> EXTI13) с защитой от дребезга */
void EXTI15_10_IRQHandler(void) {
    static uint32_t last_time = 0;
    if (READ_BIT(EXTI->PR, EXTI_PR_PR13)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR13); // Сброс флага прерывания
        if (sys_ticks - last_time > 50) {
            last_time = sys_ticks;
            btn1_pressed = 1;
        }
    }
}

/* Управление светодиодами (индексы 0..5 -> LED 1..6) */
void Set_LED(uint8_t led_idx, uint8_t state) {
    if (led_idx < 5) {
        uint32_t pin = (1U << (led_idx + 2));
        GPIOE->BSRR = state ? pin : (pin << 16);
    } else if (led_idx == 5) {
        uint32_t pin = (1U << 2);
        GPIOG->BSRR = state ? pin : (pin << 16);
    }
}

void Clear_All_LEDs(void) {
    for (uint8_t i = 0; i < 6; i++) {
        Set_LED(i, 0);
    }
}
