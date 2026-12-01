#include "init.h"
#include "it_handlers.h"

#define HOLD_TIME_2S 2000U // Порог удержания 2 секунды (в мс)
#define HOLD_TIME_4S 4000U // Порог удержания 4 секунды (в мс)

// Полупериоды мерцания (в мс) для частот 0.4 Гц, 1.1 Гц, 1.9 Гц:
// 0.4 Гц -> T = 2500 мс -> T/2 = 1250 мс
// 1.1 Гц -> T = 909 мс  -> T/2 = 455 мс
// 1.9 Гц -> T = 526 мс  -> T/2 = 263 мс
const uint16_t HalfPeriods[3] = {1250U, 455U, 263U};

// Глобальные переменные состояния
volatile uint8_t ActiveLeds = 0U;     // Число включенных светодиодов (0..6)
volatile uint8_t FreqIndex = 0U;      // Индекс частоты: 0 -> 0.4 Гц, 1 -> 1.1 Гц, 2 -> 1.9 Гц
volatile uint8_t BlinkMode = 1U;      // Режим работы: 1 -> мерцание, 0 -> простое свечение
volatile uint8_t LedBlinkState = 1U;  // Текущая фаза мерцания (1 -> горят, 0 -> погашены)

volatile uint32_t BlinkTickCount = 0U; // Счетчик мс для переключения фазы мерцания

volatile uint8_t BtnPressed = 0U;     // 1, если кнопка сейчас удерживается
volatile uint32_t BtnHoldTime = 0U;   // Текущее время удержания кнопки (мс)
volatile uint32_t BtnEventTime = 0U;  // Итоговое время последнего нажатия (мс)
volatile uint8_t BtnEventReady = 0U;  // Флаг готовности события после отпускания кнопки

int main(void)
{
    RCC_Ini();      // Настройка тактирования на 180 МГц
    GPIO_Ini();     // Настройка светодиодов, кнопки и MCO2
    EXTI_ITR_Ini(); // Настройка внешнего прерывания от кнопки PC13
    SysTick_Init(); // Настройка системного таймера на 1 кГц (1 мс)

    while (1)
    {
        // 1. Обработка нажатия/удержания кнопки
        if (BtnEventReady == 1U)
        {
            uint32_t hold_ms = BtnEventTime;
            BtnEventReady = 0U;

            if (hold_ms >= HOLD_TIME_4S)
            {
                // 3-я функция: удержание >= 4 сек -> смена режима (мерцание <-> простое свечение)
                if (BlinkMode == 1U)
                {
                    BlinkMode = 0U;
                }
                else
                {
                    BlinkMode = 1U;
                    LedBlinkState = 1U;
                    BlinkTickCount = 0U;
                }
            }
            else if (hold_ms >= HOLD_TIME_2S)
            {
                // 2-я функция: удержание >= 2 сек -> смена частоты (только в режиме мерцания!)
                if (BlinkMode == 1U)
                {
                    FreqIndex++;
                    if (FreqIndex >= 3U)
                    {
                        FreqIndex = 0U;
                    }
                    BlinkTickCount = 0U;
                }
            }
            else
            {
                // 1-я функция: короткое нажатие -> включить следующий светодиод, после 6-го выключить все
                ActiveLeds++;
                if (ActiveLeds > 6U)
                {
                    ActiveLeds = 0U;
                }
                LedBlinkState = 1U;
                BlinkTickCount = 0U;
            }
        }

        // 2. Управление светодиодами в текущем режиме
        if (BlinkMode == 1U)
        {
            // Режим мерцания
            if (BlinkTickCount >= HalfPeriods[FreqIndex])
            {
                BlinkTickCount = 0U;
                if (LedBlinkState == 1U)
                {
                    LedBlinkState = 0U;
                }
                else
                {
                    LedBlinkState = 1U;
                }
            }
            LED_Update(ActiveLeds, LedBlinkState);
        }
        else
        {
            // Режим простого свечения
            LED_Update(ActiveLeds, 1U);
        }
    }
}
