#include "init.h"

/* ============================================================================
 * 1. Тактирование: HSE (8 МГц) -> PLL -> SYSCLK = 168 МГц
 *    AHB = 168 МГц | APB1 = 42 МГц (TIM6 = 84 МГц) | APB2 = 84 МГц (TIM1 = 168 МГц)
 * ============================================================================ */
void RCC_Init(void) {
    // Запускаем внешний кварц 8 МГц и ждём стабилизации
    RCC->CR |= RCC_CR_HSEON;
    while ((RCC->CR & RCC_CR_HSERDY) == 0U);

    // Включаем тактирование PWR и выбираем режим питания Scale 1 (нужен для 168 МГц)
    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    PWR->CR |= PWR_CR_VOS;

    // Настраиваем Flash-память: 5 циклов ожидания + кэш инструкций/данных + предвыборка
    FLASH->ACR = FLASH_ACR_ICEN | FLASH_ACR_DCEN | FLASH_ACR_PRFTEN | FLASH_ACR_LATENCY_5WS;

    // Делители шин: AHB /1 (168 МГц), APB1 /4 (42 МГц), APB2 /2 (84 МГц)
    RCC->CFGR &= ~(RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2);
    RCC->CFGR |= RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

    // PLL: 8 МГц / 8 * 336 / 2 = 168 МГц (PLLQ = 7 -> 48 МГц для USB)
    RCC->PLLCFGR = (8U << RCC_PLLCFGR_PLLM_Pos)   |
                   (336U << RCC_PLLCFGR_PLLN_Pos) |
                   (0U << RCC_PLLCFGR_PLLP_Pos)   |
                   RCC_PLLCFGR_PLLSRC_HSE         |
                   (7U << RCC_PLLCFGR_PLLQ_Pos);

    // Включаем PLL и ждём готовности
    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0U);

    // Переключаем системный тактовый сигнал на PLL
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL);
}

/* ============================================================================
 * 2. GPIO: 4 встроенных светодиода и 3 кнопки
 * ============================================================================ */
void GPIO_Init(void) {
    // Подаём тактирование на порты A, D и E
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOEEN;

    /* Светодиоды PD12..PD15 -> Output (MODER = 01) */
    LED_PORT->MODER &= ~((3U << (LED_GREEN_PIN * 2U))  |
                         (3U << (LED_ORANGE_PIN * 2U)) |
                         (3U << (LED_RED_PIN * 2U))    |
                         (3U << (LED_BLUE_PIN * 2U)));

    LED_PORT->MODER |=  ((1U << (LED_GREEN_PIN * 2U))  |
                         (1U << (LED_ORANGE_PIN * 2U)) |
                         (1U << (LED_RED_PIN * 2U))    |
                         (1U << (LED_BLUE_PIN * 2U)));

    // Гасим все светодиоды сразу после настройки
    LED_PORT->BSRR = (1U << (LED_GREEN_PIN + 16U))  |
                     (1U << (LED_ORANGE_PIN + 16U)) |
                     (1U << (LED_RED_PIN + 16U))    |
                     (1U << (LED_BLUE_PIN + 16U));

    /* Встроенная кнопка B1 (PA0) -> Input (00), без подтяжки (00) */
    BTN_USER_PORT->MODER &= ~(3U << (BTN_USER_PIN * 2U));
    BTN_USER_PORT->PUPDR &= ~(3U << (BTN_USER_PIN * 2U));

    /* Внешние 3-контактные кнопки (PE11, PE13) -> Input (00), без подтяжки (00),
     * так как на самих модулях кнопок уже распаяны внешние резисторы */
    BTN1_PORT->MODER &= ~(3U << (BTN1_PIN * 2U));
    BTN1_PORT->PUPDR &= ~(3U << (BTN1_PIN * 2U));

    BTN2_PORT->MODER &= ~(3U << (BTN2_PIN * 2U));
    BTN2_PORT->PUPDR &= ~(3U << (BTN2_PIN * 2U));
}

/* ============================================================================
 * 3. Базовый таймер TIM6: прерывание строго раз в 1 мс (1 кГц)
 * ============================================================================ */
void TIM6_Init(void) {
    // Тактирование TIM6 (шина APB1 -> частота счёта таймера 84 МГц)
    RCC->APB1ENR |= RCC_APB1ENR_TIM6EN;

    // 84 МГц / 84 = 1 МГц (1 тик = 1 мкс), потолок 1000 тиков = 1 мс
    TIM6->PSC = 84U - 1U;
    TIM6->ARR = 1000U - 1U;

    // Принудительно применяем PSC/ARR и гасим вызванный этим флаг UIF
    TIM6->EGR = TIM_EGR_UG;
    TIM6->SR &= ~TIM_SR_UIF;

    // Разрешаем прерывание по переполнению в таймере и в NVIC
    TIM6->DIER |= TIM_DIER_UIE;
    NVIC_SetPriority(TIM6_DAC_IRQn, 1);
    NVIC_EnableIRQ(TIM6_DAC_IRQn);

    // Запускаем таймер
    TIM6->CR1 |= TIM_CR1_CEN;
}

/* ============================================================================
 * 4. Продвинутый таймер TIM1: аппаратный ШИМ 50 Гц на PE9 (TIM1_CH1) для сервы
 *    Шина APB2 = 84 МГц (делитель /2 > 1) -> частота таймера TIM1 = 168 МГц
 * ============================================================================ */
void TIM1_Init(void) {
    // 1. Включаем тактирование GPIOE (AHB1) и TIM1 (APB2)
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN;
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;

    // 2. Переводим PE9 в режим альтернативной функции (MODER = 10)
    SERVO_PORT->MODER &= ~(3U << (SERVO_PIN * 2U));
    SERVO_PORT->MODER |=  (2U << (SERVO_PIN * 2U));

    // 3. Выбираем альтернативную функцию AF1 (TIM1_CH1) в регистре AFR[1] (пины 8..15)
    SERVO_PORT->AFR[1] &= ~(0xFU << ((SERVO_PIN - 8U) * 4U));
    SERVO_PORT->AFR[1] |=  (1U   << ((SERVO_PIN - 8U) * 4U));

    // 4. Настраиваем частоту 50 Гц (период 20 мс = 20 000 мкс):
    //    168 МГц / (167 + 1) = 1 МГц -> ровно 1 мкс на 1 тик счётчика
    TIM1->PSC = 168U - 1U;
    TIM1->ARR = 20000U - 1U;

    // 5. Начальная ширина импульса — положение «Закрыто» (0° = 500 мкс)
    TIM1->CCR1 = SERVO_PULSE_MIN;

    // 6. Настраиваем канал 1: выход (CC1S = 00), буферизация (OC1PE = 1), PWM Mode 1 (OC1M = 110)
    TIM1->CCMR1 &= ~(TIM_CCMR1_CC1S | TIM_CCMR1_OC1M);
    TIM1->CCMR1 |= TIM_CCMR1_OC1PE | (6U << TIM_CCMR1_OC1M_Pos);

    // Включаем буферизацию регистра ARR (хорошая практика для ШИМ)
    TIM1->CR1 |= TIM_CR1_ARPE;

    // 7. Разрешаем выход канала 1 (активный высокий уровень: CC1P = 0)
    TIM1->CCER &= ~TIM_CCER_CC1P;
    TIM1->CCER |= TIM_CCER_CC1E;

    // 8. ОБЯЗАТЕЛЬНО для TIM1/TIM8: включаем главный выход (Main Output Enable)
    TIM1->BDTR |= TIM_BDTR_MOE;

    // 9. Принудительно загружаем PSC, ARR и CCR1 в рабочие регистры и запускаем таймер
    TIM1->EGR = TIM_EGR_UG;
    TIM1->CR1 |= TIM_CR1_CEN;
}

/* ============================================================================
 * 5. АЦП ADC1: 12 бит, одиночный режим, вход PA1 (ADC1_IN1)
 *    Шина APB2 = 84 МГц -> предделитель /4 -> ADCCLK = 21 МГц (лимит 36 МГц)
 * ============================================================================ */
void ADC1_Init(void) {
    // 1. Включаем тактирование GPIOA (AHB1) и ADC1 (APB2)
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // 2. Настраиваем PA1 в аналоговый режим (MODER = 11) и отключаем подтяжки (PUPDR = 00)
    POT_PORT->MODER |=  (3U << (POT_PIN * 2U));
    POT_PORT->PUPDR &= ~(3U << (POT_PIN * 2U));

    // 3. Общий предделитель АЦП (ADCPRE = 01 -> деление PCLK2 на 4: 84 / 4 = 21 МГц)
    ADC->CCR &= ~ADC_CCR_ADCPRE;
    ADC->CCR |=  ADC_CCR_ADCPRE_0;

    // 4. CR1 = 0: разрешение 12 бит (RES = 00), режим сканирования выключен (SCAN = 0)
    ADC1->CR1 = 0U;

    // 5. CR2: выравнивание вправо (ALIGN = 0), одиночный режим (CONT = 0),
    //    флаг EOC выставляется после каждого преобразования (EOCS = 1)
    ADC1->CR2 = ADC_CR2_EOCS;

    // 6. Время выборки для канала 1 (SMPR2 хранит настройки каналов 0..9, по 3 бита на канал):
    //    ставим максимум 111 (480 тактов ADCCLK) для стабильного чтения потенциометра до 100 кОм
    ADC1->SMPR2 &= ~(7U << (POT_ADC_CHANNEL * 3U));
    ADC1->SMPR2 |=  (7U << (POT_ADC_CHANNEL * 3U));

    // 7. Длина регулярной последовательности = 1 преобразование (L = 0000)
    ADC1->SQR1 = 0U;

    // 8. Назначаем канал 1 первым в последовательности (SQ1)
    ADC1->SQR3 = (POT_ADC_CHANNEL << ADC_SQR3_SQ1_Pos);

    // 9. Включаем модуль АЦП (ADON = 1)
    ADC1->CR2 |= ADC_CR2_ADON;
}
