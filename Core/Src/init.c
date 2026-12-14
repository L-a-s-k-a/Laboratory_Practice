#include "init.h"

/* Настройка тактирования: HSE (8 МГц) -> PLL -> SYSCLK = 180 МГц
   AHB = 180 МГц, APB1 = 45 МГц, APB2 = 90 МГц, MCO2 (PC9) = 36 МГц */
void SystemClock_Config(void) {

    // настройка источника тактирования

    // сброс RCC_CFGR
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80); 
    CLEAR_REG(RCC->CFGR);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);

    //сброс PLL
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);

    //сброс HSE и CSS
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP); // отключение Bypass. выключаем после отключения HSE

    //включение HSE и CSS
    SET_BIT(RCC->CR, RCC_CR_HSEON);
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    SET_BIT(RCC->CR, RCC_CR_CSSON);

    // настройка PLL
    /*
    формула расчета частоты с выхода PLL выглядит следующим образом:
    PLL_freq= (HSE_freq / M) * N/P
    HSE_freq=16 МГц
    вход в VCO должен быть в пределах 1-2 МГц, потому M=4
    выход с VCO должен находиться в пределах 100-432 МГц. для простоты расчета N=180
    VCO_exit_freq=4*180=360 МГц
    для частоты  PLL_freq=180 МГц значение P необходимо выбрать как P=2
    */

    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE); //16 МГц
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, 4 << RCC_PLLCFGR_PLLM_Pos);   //M
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN, 180 << RCC_PLLCFGR_PLLN_Pos); //N
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP);                               //P

    // включение PLL
    
    SET_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);

    //настройка задержки flash памяти на 5 тактов ожидания

    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS); 

    //настройка делителей шины AHB и APB

    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE,  RCC_CFGR_HPRE_DIV1);  //180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4); //45 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2); //90 Мгц

    // настройка завершена, далее переключение ядра на выход с PLL

    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);

    // настройка выхода MCO для проверки тактирования  осциллографом(если надо...)

    MODIFY_REG(RCC->CFGR, RCC_CFGR_MCO2PRE, RCC_CFGR_MCO2PRE_Msk);
    CLEAR_BIT(RCC->CFGR, RCC_CFGR_MCO2);
}

/* LED1=PC6, LED2=PC7, LED3=PB5, LED4=PB3, LED5=PA4, LED6=PB4
   Кн.1=PB15 (Pull-Up -> GND), Кн.2=PB12 (Pull-Up -> GND), Кн.3=PC13 (Pull-Down -> +3.3V), MCO2=PC9 */
void GPIO_Config(void) {

    // тактирование портов A B C
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN);
    
    // Выходы светодиодов

    MODIFY_REG(GPIOC->MODER, GPIO_MODER_MODER6_Msk | GPIO_MODER_MODER7_Msk,
                             GPIO_MODER_MODER6_0   | GPIO_MODER_MODER7_0);
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER3_Msk | GPIO_MODER_MODER4_Msk | GPIO_MODER_MODER5_Msk,
                             GPIO_MODER_MODER3_0   | GPIO_MODER_MODER4_0   | GPIO_MODER_MODER5_0);
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODER4_Msk, GPIO_MODER_MODER4_0);

    CLEAR_BIT(GPIOC->OTYPER, GPIO_OTYPER_OT6 | GPIO_OTYPER_OT7);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT3 | GPIO_OTYPER_OT4 | GPIO_OTYPER_OT5);
    CLEAR_BIT(GPIOA->OTYPER, GPIO_OTYPER_OT4);

    /* Входы кнопок:
       PB12 и PB15 - Input + Pull-Up (01)
       PC13  - Input + Pull-Down (10) */

    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODER12_Msk | GPIO_MODER_MODER15_Msk); //input = 00
    MODIFY_REG(GPIOB->PUPDR, GPIO_PUPDR_PUPD12_Msk | GPIO_PUPDR_PUPD15_Msk,
                             GPIO_PUPDR_PUPD12_0   | GPIO_PUPDR_PUPD15_0);

    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODER13_Msk); //input = 00
    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13_Msk, GPIO_PUPDR_PUPD13_1);

    // Выход MCO2 на PC9 (если надо...)

    MODIFY_REG(GPIOC->MODER,   GPIO_MODER_MODER9_Msk,    GPIO_MODER_MODER9_1); // alt режим
    MODIFY_REG(GPIOC->OSPEEDR, GPIO_OSPEEDR_OSPEED9_Msk, GPIO_OSPEEDR_OSPEED9_Msk);  //36 МГц
    MODIFY_REG(GPIOC->AFR[1],  GPIO_AFRH_AFSEL9_Msk,     0x0); // настройка AFR и пина 9
}

// Внешние прерывания по обоим фронтам для линий 12, 13, 15 
void EXTI_Config(void) {

    //включение тактирования для модуля syscfg на 90 Мгц

    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);

    //привязка пинов  PB12, PC13, PB15   к соответствующим линиям EXTI
    MODIFY_REG(SYSCFG->EXTICR[3], // отвечает за линии 12-15
               SYSCFG_EXTICR4_EXTI12_Msk | SYSCFG_EXTICR4_EXTI13_Msk | SYSCFG_EXTICR4_EXTI15_Msk,
               SYSCFG_EXTICR4_EXTI12_PB  | SYSCFG_EXTICR4_EXTI13_PC  | SYSCFG_EXTICR4_EXTI15_PB); 

    //разрешаем прерывания по линиям 12 13 15
    SET_BIT(EXTI->IMR,  EXTI_IMR_MR12  | EXTI_IMR_MR13  | EXTI_IMR_MR15); 
    /* прерывания по 2 фронтам: нарастающему и спадающему,
       отслеживание как нажатия, так и отпускания кнопок */
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR12 | EXTI_RTSR_TR13 | EXTI_RTSR_TR15);
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR12 | EXTI_FTSR_TR13 | EXTI_FTSR_TR15);
    //сброс битов в регистре запросов(pending register) для исключения ложных срабатываний
    SET_BIT(EXTI->PR, EXTI_PR_PR12 | EXTI_PR_PR13 | EXTI_PR_PR15);
    // настройка приоритета
    NVIC_SetPriority(EXTI15_10_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0));// самый высокий приоритет
    NVIC_EnableIRQ(EXTI15_10_IRQn); //разрешение прерываний
}

// Системный таймер SysTick: 1 тик = 1 мс (180 МГц / 180000 = 1000 Гц) 
//генерация прерываний будет происходить раз в 1 мс
void SysTick_Config_1ms(void) {
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);  //остановка таймера перед настройкой
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk); // выбор источника тактирования AHB
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);   // разрешение прерываний
    // установка периода срабатывания 1 мс
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk, 179999 << SysTick_LOAD_RELOAD_Pos); 
    SysTick->VAL = 0; //сброс значения
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk); // запуск таймера
}
