#include "init.h"
#include "it_handlers.h"

// Полупериоды мерцания (в мс) для частот 0.4 Гц, 1.1 Гц, 1.9 Гц:
// 0.4 Гц -> T = 2500 мс -> T/2 = 1250 мс
// 1.1 Гц -> T = 909 мс  -> T/2 = 455 мс
// 1.9 Гц -> T = 526 мс  -> T/2 = 263 мс
const uint16_t HalfPeriods[3] = {1250U, 455U, 263U};
const float FreqValues[3] = {0.4f, 1.1f, 1.9f}; // Частоты в Гц для графика

// Глобальные переменные состояния
volatile uint8_t ActiveLeds = 0U;  // Сколько светодиодов сейчас включено (0..6)
volatile uint8_t SelectedLed = 1U; // Номер выбранного светодиода по кругу (1..6)

// Индивидуальные настройки для каждого из 6 светодиодов (индексы 0..5):
volatile uint8_t LedMode[6] = {1U, 1U, 1U, 1U, 1U, 1U};  // 1 -> мерцание, 0 -> простое свечение
volatile uint8_t LedFreq[6] = {0U, 0U, 0U, 0U, 0U, 0U};  // 0 -> 0.4 Гц, 1 -> 1.1 Гц, 2 -> 1.9 Гц
volatile uint8_t LedState[6] = {1U, 1U, 1U, 1U, 1U, 1U}; // Текущее состояние мерцания (1 -> горит, 0 -> погашен)
volatile uint32_t LedTick[6] = {0U, 0U, 0U, 0U, 0U, 0U}; // Счетчики мс для каждого светодиода

// Переменные для выбранного светодиода (SelectedLed) — для графиков в MCUViewer
volatile uint8_t CurrentLedState = 0U; // Реальное свечение выбранного светодиода (0 -> выкл, 1 -> горит)
volatile float CurrentLedFreq = 0.0f;  // Реальная частота в Гц (0.4, 1.1, 1.9; при свечении/выкл -> 0.0)
volatile uint32_t CurrentLedTick = 0U; // Счетчик системного таймера SysTick для выбранного светодиода (мс)

// Переменные кнопок
volatile uint8_t BtnTracking = 0U;    // 1 -> 1-я кнопка сейчас нажата/отслеживается
volatile uint32_t BtnHoldTime = 0U;   // Время удержания 1-й кнопки (мс)
volatile uint8_t BtnEvent = 0U;       // Событие 1-й кнопки (PF0): 0 -> нет, 1 -> клик, 2 -> 2 сек, 3 -> 4 сек
volatile uint8_t BtnSelectEvent = 0U; // Событие 2-й кнопки (PF1): 1 -> выбрать следующий светодиод (1..6)

int main(void)
{
    RCC_Ini();      // Настройка тактирования на 180 МГц
    GPIO_Ini();     // Настройка светодиодов, кнопок PF0/PF1 и MCO2
    EXTI_ITR_Ini(); // Настройка внешних прерываний EXTI0 (PF0) и EXTI1 (PF1)
    SysTick_Init(); // Настройка системного таймера на 1 кГц (1 мс)

    while (1)
    {
        // 1. Обработка 2-й кнопки (PF1): выбор светодиода по кругу (1 -> 2 -> ... -> 6 -> 1)
        if (BtnSelectEvent == 1U)
        {
            BtnSelectEvent = 0U;
            SelectedLed++;
            if (SelectedLed > 6U)
            {
                SelectedLed = 1U;
            }
        }

        // 2. Обработка 1-й кнопки (PF0)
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
                // 2-я функция: удержание 2 сек -> смена частоты ВЫБРАННОГО светодиода (SelectedLed)
                // Работает ТОЛЬКО если этот светодиод в режиме мерцания (LedMode == 1)
                uint8_t sel = SelectedLed - 1U;
                if (LedMode[sel] == 1U)
                {
                    LedFreq[sel]++;
                    if (LedFreq[sel] >= 3U)
                    {
                        LedFreq[sel] = 0U;
                    }
                    LedState[sel] = 1U;
                    LedTick[sel] = 0U;
                }
            }
            else if (event == 3U)
            {
                // 3-я функция: удержание 4 сек -> смена режима ВЫБРАННОГО светодиода (мерцание <-> свечение)
                uint8_t sel = SelectedLed - 1U;
                if (LedMode[sel] == 1U)
                {
                    LedMode[sel] = 0U; // Переход на простое свечение
                }
                else
                {
                    LedMode[sel] = 1U; // Возврат на мерцание
                    LedState[sel] = 1U;
                    LedTick[sel] = 0U;
                }
            }
        }

        // 3. Независимое обновление каждого из 6 светодиодов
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

        // 4. Обновление переменных выбранного светодиода (SelectedLed) для графиков MCUViewer
        uint8_t sel = SelectedLed - 1U;
        if (sel >= ActiveLeds)
        {
            // Выбранный светодиод сейчас выключен
            CurrentLedState = 0U;
            CurrentLedFreq = 0.0f;
            CurrentLedTick = 0U;
        }
        else if (LedMode[sel] == 0U)
        {
            // Выбранный светодиод в режиме простого свечения
            CurrentLedState = 1U;
            CurrentLedFreq = 0.0f;
            CurrentLedTick = 0U;
        }
        else
        {
            // Выбранный светодиод в режиме мерцания
            CurrentLedState = LedState[sel];
            CurrentLedFreq = FreqValues[LedFreq[sel]];
            CurrentLedTick = LedTick[sel];
        }
    }
}
