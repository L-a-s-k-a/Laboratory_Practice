#include "init.h"
#include "it_handlers.h"

// Полупериоды мерцания (в мс) для частот 0.4 Гц, 1.1 Гц, 1.9 Гц:
// 0.4 Гц -> T = 2500 мс -> T/2 = 1250 мс
// 1.1 Гц -> T = 909 мс  -> T/2 = 455 мс
// 1.9 Гц -> T = 526 мс  -> T/2 = 263 мс
const uint16_t HalfPeriods[3] = {1250U, 455U, 263U};

// Глобальные переменные состояния
volatile uint8_t ActiveLeds = 0U; // Сколько светодиодов сейчас включено (0..6)

// Индивидуальные настройки для каждого из 6 светодиодов (индексы 0..5):
volatile uint8_t LedMode[6] = {1U, 1U, 1U, 1U, 1U, 1U};  // 1 -> мерцание, 0 -> простое свечение
volatile uint8_t LedFreq[6] = {0U, 0U, 0U, 0U, 0U, 0U};  // 0 -> 0.4 Гц, 1 -> 1.1 Гц, 2 -> 1.9 Гц
volatile uint8_t LedState[6] = {1U, 1U, 1U, 1U, 1U, 1U}; // Текущее состояние мерцания (1 -> горит, 0 -> погашен)
volatile uint32_t LedTick[6] = {0U, 0U, 0U, 0U, 0U, 0U}; // Счетчики мс для каждого светодиода

// Переменные кнопки
volatile uint8_t BtnTracking = 0U;  // 1 -> кнопка сейчас нажата/отслеживается
volatile uint32_t BtnHoldTime = 0U; // Время удержания кнопки (мс)
volatile uint8_t BtnEvent = 0U;     // Событие кнопки: 0 -> нет, 1 -> клик, 2 -> 2 сек, 3 -> 4 сек

int main(void)
{
    RCC_Ini();      // Настройка тактирования на 180 МГц
    GPIO_Ini();     // Настройка светодиодов, кнопки PF0 и MCO2
    EXTI_ITR_Ini(); // Настройка внешнего прерывания EXTI0 от кнопки PF0
    SysTick_Init(); // Настройка системного таймера на 1 кГц (1 мс)

    while (1)
    {
        // 1. Обработка события от кнопки
        if (BtnEvent != 0U)
        {
            uint8_t event = BtnEvent;
            BtnEvent = 0U;

            if (event == 1U)
            {
                // 1-я функция: короткое нажатие -> включить следующий светодиод, после 6-го выключить все
                if (ActiveLeds < 6U)
                {
                    uint8_t idx = ActiveLeds;
                    ActiveLeds++;

                    // Новый светодиод стартует в режиме мерцания на 0.4 Гц
                    LedMode[idx] = 1U;
                    LedFreq[idx] = 0U;
                    LedState[idx] = 1U;
                    LedTick[idx] = 0U;
                }
                else
                {
                    // После 6-го светодиода выключаем все и сбрасываем настройки
                    ActiveLeds = 0U;
                    for (uint8_t i = 0U; i < 6U; i++)
                    {
                        LedMode[i] = 1U;
                        LedFreq[i] = 0U;
                        LedState[i] = 1U;
                        LedTick[i] = 0U;
                    }
                }
            }
            else if (event == 2U)
            {
                // 2-я функция: удержание 2 сек -> смена частоты ПОСЛЕДНЕГО включенного светодиода
                // Работает ТОЛЬКО если этот светодиод находится в режиме мерцания (LedMode == 1)
                if (ActiveLeds > 0U)
                {
                    uint8_t last = ActiveLeds - 1U;
                    if (LedMode[last] == 1U)
                    {
                        LedFreq[last]++;
                        if (LedFreq[last] >= 3U)
                        {
                            LedFreq[last] = 0U;
                        }
                        LedState[last] = 1U;
                        LedTick[last] = 0U;
                    }
                }
            }
            else if (event == 3U)
            {
                // 3-я функция: удержание 4 сек -> смена режима ПОСЛЕДНЕГО включенного светодиода (мерцание <-> свечение)
                if (ActiveLeds > 0U)
                {
                    uint8_t last = ActiveLeds - 1U;
                    if (LedMode[last] == 1U)
                    {
                        LedMode[last] = 0U; // Переход на простое свечение
                    }
                    else
                    {
                        LedMode[last] = 1U; // Возврат на мерцание
                        LedState[last] = 1U;
                        LedTick[last] = 0U;
                    }
                }
            }
        }

        // 2. Независимое обновление каждого из 6 светодиодов
        for (uint8_t i = 0U; i < 6U; i++)
        {
            if (i >= ActiveLeds)
            {
                // Светодиод не включен -> гасим
                LED_Set(i + 1U, 0U);
            }
            else if (LedMode[i] == 0U)
            {
                // Режим простого свечения -> горит постоянно
                LED_Set(i + 1U, 1U);
            }
            else
            {
                // Режим мерцания со своей частотой
                if (LedTick[i] >= HalfPeriods[LedFreq[i]])
                {
                    LedTick[i] = 0U;
                    if (LedState[i] == 1U)
                    {
                        LedState[i] = 0U;
                    }
                    else
                    {
                        LedState[i] = 1U;
                    }
                }
                LED_Set(i + 1U, LedState[i]);
            }
        }
    }
}
