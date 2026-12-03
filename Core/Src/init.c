#include "init.h"

void RCC_Init(void) {
    // Код настройки RCC из методички (раздел 1.3.5)
    // Настройка HSE, PLL, FLASH_ACR и т.д.
 /* Предварительная очистка регистров RCC */ 
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U); 
    CLEAR_REG(RCC->CFGR); 
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET); 
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON); 
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET); 
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON); 
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET); 
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP); 
 
    /* Настройка главного регистра RCC */ 
    SET_BIT(RCC->CR, RCC_CR_HSEON); //Запускаем внешний кварцевый резонатор 
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET); //Ждём пока он запустится 
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP); //Сбросим бит байпаса в 0, если вдруг там что-то лежит 
    SET_BIT(RCC->CR, RCC_CR_CSSON); //Запустим Clock detector 
     
    /* Настройка регистров PLL 
     * Предварительная очистка регистра 
     * В качестве источника тактирования для PLL выбирается HSE 
     * Мы сначала делим входную частоту (HSE) на 4 (получаем 2 МГц), затем умножаем на 180 и снова делим на 2, таким образом получаем 180МГц 
     * Включаем работу PLL 
     */ 
    CLEAR_REG(RCC->PLLCFGR); 
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE); 
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2); //Выставляем предделитель входной частоты PLL на 4  
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk, RCC_PLLCFGR_PLLN_2 | RCC_PLLCFGR_PLLN_4 | RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_7); 
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk); //Настраиваем предделитель получившейся частоты после умножения. Иными словами, получаем итоговую частоту PLL 
    SET_BIT(RCC->CR, RCC_CR_PLLON); //Запустим PLL 
    while(READ_BIT(RCC->CR, RCC_CR_PLLRDY)); //Ждём запуска PLL 
 
    /* Настройка основных конфигураций RCC 
     * В качестве системных часов выбираем выход PLL 
     * Настраиваем предделители шин AHB и APB 
     * Настраиваем выходы MCO1 и MCO2 для внешней оценки настроенной системы тактирования 
     */ 
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL); //Выбираем PLL в качестве System Clock 
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1); //Предделитель AHB, без делителя 
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4); //Предделитель APВ1, делим на 4 
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2); //Предделитель APВ2, делим на 2 
    MODIFY_REG(RCC->CFGR, RCC_CFGR_MCO2PRE, RCC_CFGR_MCO2PRE_Msk); //Предделитель на выходе MCO2 (PC9) = 5 
    CLEAR_BIT(RCC->CFGR, RCC_CFGR_MCO2); //Настраиваем на выход MCO2 - System clock 
    /* Настройка задержки внутренней памяти 
     * Выставление битов LATENCY регистра FLASH_ACR в позицию 5SW (6 CPU cycles).  
     * Данная настройка необходима при увеличении системной частоты тактирования свыше 20 МГц. Таблица 12 RM0090 
     */ 
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
}

void GPIO_Init(void) {
    // Включаем тактирование портов B и C
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN);
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOCEN);

    //Пины светодиодов на выход
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE0_0);   // PB0
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE1_0);   // PB1
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE2_0);   // PB2
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE5_0);   // PB5
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE6_0);   // PB6
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE8_0);   // PB8

    // Настройка кнопки (PC13) в режим Input
    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODE13_1 | GPIO_MODER_MODE13_0);
    SET_BIT(GPIOC->PUPDR, GPIO_PUPDR_PUPD13_1);
}
//Внешний контроллер прерываний
void EXTI_Init(void) {
	SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN); //Включение тактирования периферии SYSCFG 
	MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC); //Настройка мультиплексора на вывод линии прерывания EXTI13 на PC13 
	SET_BIT(EXTI->IMR, EXTI_IMR_MR13); //Настройка маскирования 13 линии 
	SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13); //Настройка детектирования нарастающего фронта 13 линии 
	SET_BIT(EXTI->FTSR, EXTI_FTSR_TR13); //Настройка детектирования спадающего фронта 13 линии 
	NVIC_SetPriority(EXTI15_10_IRQn, 
	NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0)); 
	//Установка 0 приоритета прерывания для вектора EXTI15_10 
	NVIC_EnableIRQ(EXTI15_10_IRQn); //Включение прерывания по вектору EXTI15_10
    // код из методички (раздел 2.4.4)
    // Настройка SYSCFG, EXTI_IMR, EXTI_RTSR, EXTI_FTSR (на оба фронта)
    // Настройка NVIC
}

void SysTick_Init(void) {
	CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk); //На всякий случай, предварительно, выключим счётчик 
	SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk); //Разрешаем прерывание по системному таймеру 
	SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk); //Источник тактирования будет идти из AHB без деления 
	MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk, 179999 << SysTick_LOAD_RELOAD_Pos); //Значение с которого начинается счёт, эквивалентное 1 кГц 
	MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk, 179999 << SysTick_VAL_CURRENT_Pos); //Очистка поля 
	SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk); //Включим счётчик 
    // Код из методички (раздел 3.3)
    // Настройка на прерывание каждые 1 мс (RELOAD = 179999)
}