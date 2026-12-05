#include "init.h" 
/*
 * Светодиоды:
 *  LED1 - PB0  (LD1, зелёный)
 *  LED2 - PB7  (LD2, синий)
 *  LED3 - PB14 (LD3, красный)
 *  LED4 - PA5  (D13)
 *  LED5 - PA6  (D12)
 *  LED6 - PA7  (D11)
 */
const Led_t Leds[LED_COUNT] = {  // Массив структур, описывающих каждый светодиод 
    {GPIOB, 0}, {GPIOB, 7}, {GPIOB, 14},  // LED1, LED2, LED3 на порту B, пины 0, 7, 14
    {GPIOA, 5}, {GPIOA, 6}, {GPIOA, 7}    // LED4, LED5, LED6 на порту A, пины 5, 6, 7
};

void Led_On(uint8_t index)  { Leds[index].port->BSRR = (1UL << Leds[index].pin); }
// Включение светодиода по индексу. Записываем 1 в бит N регистра BSRR 
// Биты 0..15 BSRR отвечают за установку (Set) - пин становится 1, светодиод горит
// 1UL - беззнаковое длинное число (32 бита), чтобы сдвиг был корректным

void Led_Off(uint8_t index) { Leds[index].port->BSRR = (1UL << (Leds[index].pin + 16U)); }
// Выключение светодиода. Записываем 1 в бит N+16 регистра BSRR
// Биты 16..31 BSRR отвечают за сброс (Reset) - пин становится 0, светодиод гаснет

void Leds_AllOff(void)  // Функция выключения всех светодиодов
{
    for (uint8_t i = 0; i < LED_COUNT; i++) Led_Off(i); // Цикл по всем 6 светодиодам, вызываем Led_Off для каждого
}

void RCC_Ini(void)  // Функция инициализации системы тактирования микроконтроллера
{
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U); // Устанавливаем биты HSITRIM в значение 0x80 - отклонение от оси тактирования
    CLEAR_REG(RCC->CFGR); // Полностью очищаем регистр конфигурации тактирования 
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET); // Ждём, пока очистка SWS (статус переключателя) завершится
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON); // Выключаем блок PLL
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET); // Ждём, пока PLL действительно остановится 
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON); // Выключаем внешний генератор HSE и систему безопасности тактирования CSS
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET); // Ждём, пока HSE остановится
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP); // Сбрасываем бит байпаса внешнего генератора

    SET_BIT(RCC->CR, RCC_CR_HSEON); // Включаем внешний кварцевый резонатор
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET); // Ждём стабилизации HSE
    SET_BIT(RCC->CR, RCC_CR_CSSON); // Включаем систему безопасности тактирования - детектор отказа HSE

    // Питание ядра (нужно для 180 МГц)
    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN); // Включаем тактирование блока питания PWR (шина APB1)
    MODIFY_REG(PWR->CR, PWR_CR_VOS, PWR_CR_VOS); // Устанавливаем режим Scale 1 (максимальная производительность, нужно для частот > 168 МГц)

    // PLL: 8 МГц / M(4) = 2 МГц; * N(180) = 360 МГц (VCO); / P(2) = 180 МГц; / Q(8) = 45 МГц 
    CLEAR_REG(RCC->PLLCFGR); // Очищаем регистр конфигурации PLL
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE); // Выбираем HSE (8 МГц) как источник для PLL (PLLSRC = 1)
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, 4U   << RCC_PLLCFGR_PLLM_Pos); // Делитель M = 4: 8 МГц / 4 = 2 МГц на входе VCO
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN, 180U << RCC_PLLCFGR_PLLN_Pos); // Множитель N = 180: 2 МГц * 180 = 360 МГц (VCO)
    CLEAR_BIT (RCC->PLLCFGR, RCC_PLLCFGR_PLLP);           // Делитель P = 2 (очистка битов PLLP даёт значение 2): 360 / 2 = 180 МГц (SYSCLK)
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLQ, 8U   << RCC_PLLCFGR_PLLQ_Pos); // Делитель Q = 8: 360 / 8 = 45 МГц (для USB/SDIO/RNG)

    SET_BIT(RCC->CR, RCC_CR_PLLON); // Включаем блок PLL
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET);    // Ждём захвата PLL (флаг PLLRDY = 1)

    // Over-drive (для частот выше 168 МГц)
    SET_BIT(PWR->CR, PWR_CR_ODEN); // Включаем режим Over-drive (повышенное питание для стабильной работы на 180 МГц)
    while (READ_BIT(PWR->CSR, PWR_CSR_ODRDY) == RESET); // Ждём готовности Over-drive
    SET_BIT(PWR->CR, PWR_CR_ODSWEN); // Включаем Over-drive для ядра (switch)
    while (READ_BIT(PWR->CSR, PWR_CSR_ODSWRDY) == RESET); // Ждём готовности переключения

    // Задержка Flash ставится ДО перехода на высокую частоту
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS); // Устанавливаем 5 циклов ожидания Flash (нужно для 180 МГц)
    SET_BIT(FLASH->ACR, FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN); // Включаем буфер предвыборки, кэш инструкций и кэш данных
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_5WS); // Проверяем, что задержка действительно установилась

    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE,  RCC_CFGR_HPRE_DIV1);   // Делитель AHB = 1: частота AHB = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);  // Делитель APB1 = 4: частота APB1 = 180/4 = 45 МГц (максимум для APB1)
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2);  // Делитель APB2 = 2: частота APB2 = 180/2 = 90 МГц (максимум для APB2)

    // Переключение SYSCLK на PLL
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL); // Выбираем PLL как источник системного тактирования 
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL); // Ждём, пока переключатель действительно перейдёт на PLL 
}

void GPIO_Ini(void)  // Функция инициализации портов GPIO 
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN |  // Включаем тактирование портов A, B, C, F (все на шине AHB1)
                          RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOFEN);
    (void)RCC->AHB1ENR;   // Фиктивное чтение регистра - небольшая задержка после включения тактирования 

    for (uint8_t i = 0; i < LED_COUNT; i++) {  
        GPIO_TypeDef *p = Leds[i].port;  // Получаем указатель на порт текущего светодиода
        uint8_t pin = Leds[i].pin;       // Получаем номер пина текущего светодиода
        MODIFY_REG(p->MODER,   3UL << (pin * 2U), 1UL << (pin * 2U));  // Устанавливаем биты режима пина в 01 (Output). 3UL << (pin*2) - маска двух битов пина
        CLEAR_BIT (p->OTYPER,  1UL << pin);                            // Устанавливаем тип выхода Push-Pull (бит = 0)
        MODIFY_REG(p->OSPEEDR, 3UL << (pin * 2U), 1UL << (pin * 2U));  // Устанавливаем скорость Medium (01)
        CLEAR_BIT (p->PUPDR,   3UL << (pin * 2U));                     // Отключаем подтяжку Pull-Up/Pull-Down (00)
    }
    Leds_AllOff();  // Выключаем все светодиоды после настройки (гарантируем начальное состояние)

    // PC13 - кнопка 1 
    CLEAR_BIT (GPIOC->MODER, GPIO_MODER_MODE13);  // Устанавливаем режим пина PC13 в 00 (Input)
    MODIFY_REG(GPIOC->PUPDR, GPIO_PUPDR_PUPD13, GPIO_PUPDR_PUPD13_1); // Подтяжка Pull-Down (10): отпущенная кнопка = 0, нажатая = 1

    // PF15 - кнопка 2 
    CLEAR_BIT (GPIOF->MODER, GPIO_MODER_MODE15);  // Устанавливаем режим пина PF15 в 00 (Input)
    MODIFY_REG(GPIOF->PUPDR, GPIO_PUPDR_PUPD15, GPIO_PUPDR_PUPD15_0); // Подтяжка Pull-Up (01): отпущенная кнопка = 1, нажатая = 0
}

// Внешние прерывания кнопок PC13 и PF15 
void EXTI_ITR_Ini(void)  // Функция инициализации контроллера внешних прерываний
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);  // Включаем тактирование блока SYSCFG (шина APB2) - нужен для маршрутизации EXTI
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI13_Msk, SYSCFG_EXTICR4_EXTI13_PC); // Настраиваем мультиплексор: EXTI13 - PC13 
    MODIFY_REG(SYSCFG->EXTICR[3], SYSCFG_EXTICR4_EXTI15_Msk, SYSCFG_EXTICR4_EXTI15_PF); // Настраиваем мультиплексор: EXTI15 - PF15 

    SET_BIT(EXTI->IMR,  EXTI_IMR_MR13  | EXTI_IMR_MR15);  // Разрешаем прерывания от линий 13 и 15 (снимаем маску)
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR13 | EXTI_RTSR_TR15); // Включаем детектор нарастающего фронта (нажатие для PC13, отпускание для PF15)
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR13 | EXTI_FTSR_TR15); // Включаем детектор спадающего фронта (отпускание для PC13, нажатие для PF15)

    NVIC_SetPriority(EXTI15_10_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0)); // Устанавливаем приоритет прерывания (группа 1, подприоритет 0)
    NVIC_EnableIRQ(EXTI15_10_IRQn); // Разрешаем прерывание EXTI15_10 в контроллере NVIC
}

void SysTick_Init(void)  // Функция инициализации системного таймера
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);  // Выключаем счётчик 
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);   // Разрешаем прерывание при достижении нуля (TICKINT = 1)
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk); // Источник тактирования = AHB (180 МГц), без деления на 8
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk,
               (180000UL - 1UL) << SysTick_LOAD_RELOAD_Pos); // Значение перезагрузки = 179999. 180 МГц / 180000 = 1000 Гц = 1 мс
    MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk, 0UL); // Сбрасываем текущее значение счётчика и флаг COUNTFLAG
    NVIC_SetPriority(SysTick_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0)); // Приоритет SysTick = 0 (самый высокий)
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);  // Включаем счётчик SysTick
}