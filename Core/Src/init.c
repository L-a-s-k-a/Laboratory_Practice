#include "init.h"

// #include "stm32f4xx.h"
/// Светодиоды:
///   LED1 - PB0  (LD1 на плате)   LED4 - PD0 (внешний)
///   LED2 - PB7  (LD2 на плате)   LED5 - PD1 (внешний)
///   LED3 - PB14 (LD3 на плате)   LED6 - PG1 (внешний)
/// Внешние светодиоды: анод на пин через резистор ~330 Ом, катод на GND.
const LedPin_t Leds[LED_COUNT] = {
    {GPIOB,  0},
    {GPIOB,  7},
    {GPIOB, 14},
    {GPIOD,  0},
    {GPIOD,  1},
    {GPIOG,  1}
};

void RCC_Ini(void){
    /// Предварительная очистка регистров RCC
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    CLEAR_REG(RCC->CFGR);
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while(READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    /// Настройка главного регистра RCC
    SET_BIT(RCC->CR, RCC_CR_HSEON);                    ///Запускаем внешний генератор HSE
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);  ///Ждём пока он запустится
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);                 ///Сбрасываем бит байпаса
    SET_BIT(RCC->CR, RCC_CR_CSSON);                    ///Запускаем Clock Security System

    /// PLL: HSE / 4 = 2 МГц, * 180 = 360 МГц (VCO), / 2 = 180 МГц
    CLEAR_REG(RCC->PLLCFGR);
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2);//Выставляем предделитель входной частоты PLL на 4

    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk,
               RCC_PLLCFGR_PLLN_2 | RCC_PLLCFGR_PLLN_4 |//Настраиваем умножение частоты, полученной после деления (частоты VCO) на х180
               RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_7);
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk);     ///PLLP = 2

 
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);/// Данная строка настраивает количество циклов задержки памяти на 6циклов CPU

    SET_BIT(RCC->CR, RCC_CR_PLLON);                    ///Запускаем PLL
    while(READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);  ///Ждём готовности PLL

    /// Делители шин и выбор источника SYSCLK
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE,  RCC_CFGR_HPRE_DIV1);   ///AHB  = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);  ///APB1 = 45 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);  ///APB2 = 90 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);         ///SYSCLK = PLL
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

void GPIO_Ini(void){
    /// Тактирование портов: B, D, G - светодиоды; G - кнопка 1; C - кнопка 2
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN |
                          RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOGEN);

    /// Светодиоды: выход, push-pull, средняя скорость, без подтяжек
    for(uint8_t i = 0; i < LED_COUNT; i++){
        GPIO_TypeDef *p = Leds[i].port;
        uint8_t n = Leds[i].pin;

        MODIFY_REG(p->MODER,   3U << (n * 2U), 1U << (n * 2U)); ///01 - Output
        CLEAR_BIT(p->OTYPER,   1U << n);                        ///Push-pull
        MODIFY_REG(p->OSPEEDR, 3U << (n * 2U), 1U << (n * 2U)); ///01 - Medium
        CLEAR_BIT(p->PUPDR,    3U << (n * 2U));                 ///Без PU/PD
        SET_BIT(p->BSRR, 1U << (n + 16U));                      ///Изначально выключен
    }

    /// Кнопка 1: PG0, вход со стяжкой к земле 
    CLEAR_BIT(GPIOG->MODER, GPIO_MODER_MODER0);
    MODIFY_REG(GPIOG->PUPDR, GPIO_PUPDR_PUPD0, GPIO_PUPDR_PUPD0_1);

    /// Кнопка 2: PC13 (USER на плате), вход со стяжкой к земле
    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODER13);
    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13, GPIO_PUPDR_PUPD13_1);
}

void EXTI_ITR_Ini(void){
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);       ///Тактирование SYSCFG

    /// Линия EXTI0  -> PG0  (кнопка 1)
    MODIFY_REG(SYSCFG->EXTICR[0], SYSCFG_EXTICR1_EXTI0_Msk,  SYSCFG_EXTICR1_EXTI0_PG);
    /// Линия EXTI13 -> PC13 (кнопка 2)
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC);

    SET_BIT(EXTI->IMR,  EXTI_IMR_MR0  | EXTI_IMR_MR13);   ///Разрешаем линии 0 и 13
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR0 | EXTI_RTSR_TR13);  ///Нарастающий фронт (нажатие)
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR0 | EXTI_FTSR_TR13);  ///Спадающий фронт (отпускание)

    NVIC_SetPriority(EXTI0_IRQn,
                     NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0));
    NVIC_SetPriority(EXTI15_10_IRQn,
                     NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0));
    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void SysTick_Init(void){
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);   ///Выключаем счётчик
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);    ///Разрешаем прерывание
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);  ///Тактирование от AHB без деления
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk,
               179999U << SysTick_LOAD_RELOAD_Pos);      ///180 МГц / 180000 = 1 кГц
    MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk,
               179999U << SysTick_VAL_CURRENT_Pos);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);     ///Включаем счётчик
}