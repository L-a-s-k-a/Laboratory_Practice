#include "init.h"

void GPIO_Init(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN ;
    
}

void RCC_Init(void) {
   
 
    // Сбрасываем калибровку внутреннего генератора (HSI) в заводское значение по умолчанию (0x80 = 128)
    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U);
    
    // Полностью очищаем регистр конфигурации тактирования (CFGR).
    // Это автоматически сбрасывает все делители шин (AHB, APB1, APB2) в значение /1 
    // и переключает системные часы на источник HSI.
    CLEAR_REG(RCC->CFGR);
    
    // Ждем аппаратного подтверждения, что мультиплексор действительно переключился на HSI.
    // (Примечание: более надежная проверка: != RCC_CFGR_SWS_HSI, так как HSI соответствует битам 00)
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    
    // Безопасно отключаем PLL перед его перенастройкой. Нельзя менять настройки работающего PLL.
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET); // Ждем, пока флаг готовности PLL не упадет в 0
    
    // Отключаем внешний генератор (HSE) и систему безопасности тактирования (CSS)
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET); // Ждем, пока флаг готовности HSE не упадет в 0
    
    // Гарантируем, что режим обхода (Bypass) выключен. 

    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);

    SET_BIT(RCC->CR, RCC_CR_HSEON); // Подаем питание и разрешаем работу внешнего кварца
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET); // Блокируем выполнение, пока кварц не стабилизируется (флаг HSERDY != 1)
    
    // Дополнительная страховка: явно обнуляем бит байпаса, если он вдруг был установлен аппаратно
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP); 
    
    // Включаем Clock Security System (CSS). 
    // Если кварц вдруг перестанет генерировать сигнал, МК автоматически переключится на HSI 
    // и сгенерирует прерывание NMI, чтобы программа могла корректно завершить работу.
    SET_BIT(RCC->CR, RCC_CR_CSSON); 


    
    //  * Математика для кварца 8 МГц: 
    //  * 1) Делим 8 МГц на M=4  -> получаем 2 МГц (допустимый вход для VCO: 1..2 МГц)
    //  * 2) Умножаем 2 МГц на N=180 -> получаем 360 МГц (допустимый диапазон VCO: 192..432 МГц)
    //  * 3) Делим 360 МГц на P=2 -> получаем итоговые 180 МГц для ядра.
    //  * 
    
    CLEAR_REG(RCC->PLLCFGR); // Очищаем регистр конфигурации PLL, чтобы начать с чистого листа
    
    // Выбираем источник тактирования для PLL: внешний кварц (HSE), а не внутренний (HSI)
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    
    // Настраиваем входной предделитель M. Макрос PLLM_2 устанавливает 2-й бит, что означает деление на 4.
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, RCC_PLLCFGR_PLLM_2); 
    
    // Настраиваем коэффициент умножения N = 180. 
    // Сумма весов битов: 4 (бит 2) + 16 (бит 4) + 32 (бит 5) + 128 (бит 7) = 180.
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk, RCC_PLLCFGR_PLLN_2 | RCC_PLLCFGR_PLLN_4 |
               RCC_PLLCFGR_PLLN_5 | RCC_PLLCFGR_PLLN_7);
    
    // Настраиваем главный выходной делитель P. 
    // Очистка битов (значение 00) в STM32F4 аппаратно означает деление на 2.
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk); 
    
    SET_BIT(RCC->CR, RCC_CR_PLLON); // Запускаем блок PLL
    while(READ_BIT(RCC->CR, RCC_CR_PLLRDY) == RESET); // Ждем, пока PLL не выйдет на стабильную частоту (флаг PLLRDY == 1)


   
    
    // Переключаем главный мультиплексор системных часов (SW): теперь источник SYSCLK = PLL
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL); 
    //  Ждем аппаратного подтверждения (SWS), что переключение действительно произошло
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL); 
    
    // Настраиваем предделители шин периферии:
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1);  // Шина AHB (HCLK) = 180 МГц / 1 = 180 МГц
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4); // Шина APB1 (PCLK1) = 180 МГц / 4 = 45 МГц (максимум для APB1)
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2); // Шина APB2 (PCLK2) = 180 МГц / 2 = 90 МГц (максимум для APB2)
    
    // Настройка вывода тактового сигнала на ножку микроконтроллера (для отладки осциллографом):
    // MCO2 находится на пине PC9.
    MODIFY_REG(RCC->CFGR, RCC_CFGR_MCO2PRE, RCC_CFGR_MCO2PRE_Msk); // Предделитель MCO2 = 5 (делим частоту на 5)
    CLEAR_BIT(RCC->CFGR, RCC_CFGR_MCO2); // Выбираем источник для MCO2: System Clock (SYSCLK)


    // При частоте ядра 180 МГц процессор работает быстрее, чем физическая память Flash может отдавать данные.
    // Добавление циклов ожидания
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
    SystemCoreClock = 180000000U; 
}


void INIT_UPRAVLENIE(GPIO_TypeDef *port, uint8_t n, uint8_t nf) {
    port->MODER &= ~(0x3U << (n * 2));
    port->MODER |= (0x2U << (n * 2));
    if (n < 8) { 
        port->AFR[0] &= ~(0xFU << (n * 4)); 
        port->AFR[0] |= ((uint32_t)nf << (n * 4)); 
    } else { 
        port->AFR[1] &= ~(0xFU << ((n - 8) * 4)); 
        port->AFR[1] |= ((uint32_t)nf << ((n - 8) * 4)); 
    }
    port->OTYPER &= ~(1U << n);
    port->OSPEEDR &= ~(0x3U << (n * 2));
    port->OSPEEDR |= (2U << (n * 2));
    port->PUPDR &= ~(0x3U << (n * 2));
}


void INIT_TIM(volatile uint32_t *rcc_reg, uint32_t bit, TIM_TypeDef *TIMX, uint32_t fp, uint8_t chan) {
    if (chan < 1U || chan > 4U) return;
    *rcc_reg |= bit; // Включает тактирование конкретного таймера в блоке RCC
    
    
    TIMX->PSC = fp - 1; 
    TIMX->CR1 |= (1U << 7); // ARPE
    TIMX->ARR = 0xFFFFU;

    if(chan == 1) {
        TIMX->CCMR1 &= ~0xFFU; TIMX->CCMR1 |= 0x68;
        TIMX->CCR1 = 0; TIMX->CCER |= (1U << 0); 
    } else if (chan == 2) {
        TIMX->CCMR1 &= ~0xFF00U; TIMX->CCMR1 |= 0x6800;
        TIMX->CCR2 = 0; TIMX->CCER |= (1U << 4); 
    } else if(chan == 3) {
        TIMX->CCMR2 &= ~0xFFU; TIMX->CCMR2 |= 0x68;
        TIMX->CCR3 = 0; TIMX->CCER |= (1U << 8); 
    } else if (chan == 4) {
        TIMX->CCMR2 &= ~0xFF00U; TIMX->CCMR2 |= 0x6800;
        TIMX->CCR4 = 0; TIMX->CCER |= (1U << 12); 
    }
    
    if (TIMX == TIM1 || TIMX == TIM8) { TIMX->BDTR |= (1U << 15); }
    
    TIMX->EGR = (1U << 0);
    
}