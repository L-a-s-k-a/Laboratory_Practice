#include "init.h"

///Счётчик миллисекунд (обновляется в Millis() по флагу SysTick)
static uint32_t ms_ticks = 0;

void GPIO_Ini(void)
{
    ///Тактирование портов B (светодиоды), C (кнопка USER), G (внешняя кнопка)
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOGEN);

    
    ///LED1 - PB0: прямое обращение к памяти (GPIOB = 0x40020400)
    
    MODIFY_REG(*(uint32_t*)(0x40020400UL + 0x00UL), 0x3UL << 0, 0x1UL << 0); ///MODER0 = 01 (выход)
    CLEAR_BIT (*(uint32_t*)(0x40020400UL + 0x04UL), 0x1UL << 0);             ///OTYPER0 = 0 (Push-Pull)
    CLEAR_BIT (*(uint32_t*)(0x40020400UL + 0x08UL), 0x3UL << 0);             ///OSPEEDR0 = 00 (low)
    CLEAR_BIT (*(uint32_t*)(0x40020400UL + 0x0CUL), 0x3UL << 0);             ///PUPDR0 = 00 (без PU/PD)

    ///LED2 - PB7: собственные директивы
    MODIFY_REG(GPIOB_MODER, GPIOB_MODE_PIN7_MASK, GPIOB_MODE_PIN7_OUT);  ///выход
    CLEAR_BIT (GPIOB_OTYPER,  GPIOB_OTYPE_PIN7_MASK);                    ///Push-Pull
    CLEAR_BIT (GPIOB_OSPEEDR, GPIOB_OSPEED_PIN7_MASK);                   ///low speed
    CLEAR_BIT (GPIOB_PUPDR,   GPIOB_PUPDR_PIN7_MASK);                    ///без PU/PD

    ///LED3 - PB14: библиотека CMSIS
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODE14, GPIO_MODER_MODE14_0);    ///выход
    CLEAR_BIT (GPIOB->OTYPER,  GPIO_OTYPER_OT_14);                       ///Push-Pull
    CLEAR_BIT (GPIOB->OSPEEDR, GPIO_OSPEEDER_OSPEEDR14);                 ///low speed
    CLEAR_BIT (GPIOB->PUPDR,   GPIO_PUPDR_PUPDR14);                      ///без PU/PD

    ///Кнопка 1 - PG0 (внешняя)
    CLEAR_BIT (GPIOG->MODER, GPIO_MODER_MODE0);                          ///вход
    MODIFY_REG(GPIOG->PUPDR, GPIO_PUPDR_PUPDR0, GPIO_PUPDR_PUPDR0_0);    ///Pull-Up

    ///Кнопка 2 - PC13
    CLEAR_BIT(GPIOC->MODER, GPIO_MODER_MODE13);                          ///вход
    CLEAR_BIT(GPIOC->PUPDR, GPIO_PUPDR_PUPDR13);                         ///без PU/PD

    ///Все светодиоды выключены
    LED_Set(LED1, LED_OFF);
    LED_Set(LED2, LED_OFF);
    LED_Set(LED3, LED_OFF);

    ///Запуск таймера для отсчёта времени
    Timer_Ini();
}

///Настройка SysTick на период 1 мс 
void Timer_Ini(void)
{
    WRITE_REG(SysTick->LOAD, (SystemCoreClock / 1000U) - 1U);
    WRITE_REG(SysTick->VAL,  0U);
    WRITE_REG(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk);
    ms_ticks = 0;
}

///Возвращает время в мс
uint32_t Millis(void)
{
    if (READ_BIT(SysTick->CTRL, SysTick_CTRL_COUNTFLAG_Msk) != 0U)  ///чтение сбрасывает флаг
    {
        ms_ticks++;
    }
    return ms_ticks;
}

///Включение/выключение светодиода через регистр BSRR
void LED_Set(uint8_t led, uint8_t state)
{
    switch (led)
    {
        case LED1:  ///прямое обращение к памяти
            WRITE_REG(*(uint32_t*)(0x40020400UL + 0x18UL),
                      state ? (0x1UL << 0) : (0x1UL << 16));
            break;

        case LED2:  ///собственные директивы
            WRITE_REG(GPIOB_BSRR, state ? GPIOB_BSRR_PIN7_SET : GPIOB_BSRR_PIN7_RESET);
            break;

        case LED3:  ///CMSIS
            WRITE_REG(GPIOB->BSRR, state ? GPIO_BSRR_BS14 : GPIO_BSRR_BR14);
            break;

        default:
            break;
    }
}

uint8_t BTN1_Pressed(void)
{
    return (READ_BIT(GPIOG->IDR, GPIO_IDR_IDR_0) == 0U) ? 1U : 0U;     ///активный 0
}

uint8_t BTN2_Pressed(void)
{
    return (READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_13) != 0U) ? 1U : 0U;    ///активная 1
}