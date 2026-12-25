#include "init.h"
#include "it_handlers.h"

#define LED_COUNT  6U
#define FREQ_COUNT 3U

#define MODE_BLINK 0U // Режим мерцания
#define MODE_SOLID 1U // Режим простого свечения

/* Маски включения (BS) и выключения (BR) для 6 светодиодов на GPIOB */
static const uint32_t LedSetMask[LED_COUNT] = {
    GPIO_BSRR_BS0,  // 1: PB0  (встроенный зелёный LD1)
    GPIO_BSRR_BS7,  // 2: PB7  (встроенный синий LD2)
    GPIO_BSRR_BS14, // 3: PB14 (встроенный красный LD3)
    GPIO_BSRR_BS1,  // 4: PB1  (внешний)
    GPIO_BSRR_BS2,  // 5: PB2  (внешний)
    GPIO_BSRR_BS15  // 6: PB15 (внешний)
};

static const uint32_t LedResetMask[LED_COUNT] = {
    GPIO_BSRR_BR0,
    GPIO_BSRR_BR7,
    GPIO_BSRR_BR14,
    GPIO_BSRR_BR1,
    GPIO_BSRR_BR2,
    GPIO_BSRR_BR15
};

#define ALL_LEDS_RESET_MASK (GPIO_BSRR_BR0  | GPIO_BSRR_BR7 | GPIO_BSRR_BR14 | \
                             GPIO_BSRR_BR1  | GPIO_BSRR_BR2 | GPIO_BSRR_BR15)

/* Полупериоды мерцания (в мс) для частот варианта №8: 0.3 Гц, 1.5 Гц, 2.2 Гц */
static const uint16_t BlinkHalfPeriodMs[FREQ_COUNT] = {
    1667U, // 0.3 Гц (T = 3334 мс)
    333U,  // 1.5 Гц (T = 666 мс)
    227U   // 2.2 Гц (T = 454 мс)
};

/* Глобальные переменные состояния (удобно выводить на графики в STMViewer) */
uint8_t ActiveLed = 0U;         // Номер активного светодиода (0..5)
uint8_t FreqIndex = 0U;         // Индекс частоты: 0 -> 0.3 Гц, 1 -> 1.5 Гц, 2 -> 2.2 Гц
uint8_t WorkMode  = MODE_BLINK; // Режим работы: 0 -> мерцание, 1 -> постоянное свечение
uint8_t LedState  = 1U;         // Текущее состояние активного светодиода (0/1)

int main(void)
{
    RCC_Ini();       // Инициализация тактирования (180 МГц)
    GPIO_Ini();      // Инициализация портов GPIOB и GPIOC
    EXTI_ITR_Ini();  // Инициализация внешнего прерывания по кнопке PC13
    SysTick_Init();  // Инициализация системного таймера SysTick (1 мс)

    /* Начальное состояние: включён 1-й светодиод (PB0) в режиме мерцания 0.3 Гц */
    SET_BIT(GPIOB->BSRR, ALL_LEDS_RESET_MASK);
    SET_BIT(GPIOB->BSRR, LedSetMask[ActiveLed]);
    GlobalTickCount = 0U;

    while (1)
    {
        /* 1. Обработка событий от кнопки */
        if (BtnEvent != BTN_EVENT_NONE)
        {
            uint8_t event = BtnEvent;
            BtnEvent = BTN_EVENT_NONE;

            if (event == BTN_EVENT_SHORT)
            {
                /* 1-я функция: выключаем предыдущий светодиод, включаем следующий (циклично) */
                SET_BIT(GPIOB->BSRR, LedResetMask[ActiveLed]);
                ActiveLed = (ActiveLed + 1U) % LED_COUNT;
                LedState = 1U;
                GlobalTickCount = 0U;
                SET_BIT(GPIOB->BSRR, LedSetMask[ActiveLed]);
            }
            else if (event == BTN_EVENT_HOLD_2S)
            {
                /* 2-я функция: смена частоты (не активируется в режиме простого свечения) */
                if (WorkMode == MODE_BLINK)
                {
                    FreqIndex = (FreqIndex + 1U) % FREQ_COUNT;
                    GlobalTickCount = 0U;
                    LedState = 1U;
                    SET_BIT(GPIOB->BSRR, LedSetMask[ActiveLed]);
                }
            }
            else if (event == BTN_EVENT_HOLD_4S)
            {
                /* 3-я функция: переключение режима (мерцание <-> простое свечение) */
                WorkMode = (WorkMode == MODE_BLINK) ? MODE_SOLID : MODE_BLINK;
                GlobalTickCount = 0U;
                LedState = 1U;
                SET_BIT(GPIOB->BSRR, LedSetMask[ActiveLed]);
            }
        }

        /* 2. Управление активным светодиодом в соответствии с выбранным режимом */
        if (WorkMode == MODE_SOLID)
        {
            LedState = 1U;
            SET_BIT(GPIOB->BSRR, LedSetMask[ActiveLed]);
        }
        else
        {
            if (GlobalTickCount >= BlinkHalfPeriodMs[FreqIndex])
            {
                GlobalTickCount = 0U;
                LedState = !LedState;

                if (LedState != 0U)
                {
                    SET_BIT(GPIOB->BSRR, LedSetMask[ActiveLed]);
                }
                else
                {
                    SET_BIT(GPIOB->BSRR, LedResetMask[ActiveLed]);
                }
            }
        }
    }
}