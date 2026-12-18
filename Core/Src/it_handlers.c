#include "it_handlers.h"

/* 0 — если при нажатии 2-й кнопки на PA0 приходит 0 (инверсная логика)
 * 1 — если при нажатии на PA0 приходит 1 (обычная логика) */
#define BTN2_PRESSED_STATE 0

/* Переменные из main.c */
extern volatile uint8_t ActiveLedsCount;
extern volatile uint8_t SelectedLed;
extern volatile uint8_t LedFreqMode[6];
extern volatile uint8_t LedState[6];

extern volatile uint8_t Led1_State, Led2_State, Led3_State, Led4_State, Led5_State, Led6_State;
extern volatile uint8_t Led1_Freq_x10, Led2_Freq_x10, Led3_Freq_x10, Led4_Freq_x10, Led5_Freq_x10, Led6_Freq_x10;

extern volatile uint16_t GlobalTickCount;
extern volatile uint8_t Btn1Count;
extern volatile uint8_t Btn2ShortCount;
extern volatile uint8_t Btn2HoldCount;
extern volatile uint8_t Btn2Pressed;
extern volatile uint16_t Btn2HoldTick;

/* Диагностическая переменная для STMViewer: показывает реальный уровень (0 или 1) на пине PA0 */
volatile uint8_t PinPA0_Raw = 0;

/* Вспомогательные таймеры дребезга и мигания */
uint16_t Btn1DebounceTick = DELAY_BUTTON_FILTER;
uint16_t Btn2DebounceTick = DELAY_BUTTON_FILTER;
uint16_t LedTick[6] = {0, 0, 0, 0, 0, 0};
uint8_t Btn2HoldHandled = 0;

/* Полупериоды в мс для частот 0.3 Гц, 1 Гц, 1.6 Гц */
const uint16_t HalfPeriodMs[3] = {1667, 500, 313};
const uint8_t FreqValue_x10[3] = {3, 10, 16};

void SysTick_Handler(void)
{
    GlobalTickCount++;

    if (Btn1DebounceTick < 5000) Btn1DebounceTick++;
    if (Btn2DebounceTick < 5000) Btn2DebounceTick++;

    /* Считываем реальное состояние пина PA0 (0 или 1) */
    uint8_t pa0 = (READ_BIT(GPIOA->IDR, GPIO_IDR_ID0) != RESET) ? 1 : 0;
    PinPA0_Raw = pa0;

    /* Обработка 2-й кнопки: короткое нажатие и удержание 2 секунды */
    if (Btn2Pressed == 1)
    {
        if (Btn2DebounceTick < DELAY_BUTTON_FILTER)
        {
            /* Первые 100 мс игнорируем дребезг, но время удержания продолжаем считать */
            if (Btn2HoldTick < HOLD_TIME_2SEC) Btn2HoldTick++;
        }
        else if (pa0 == BTN2_PRESSED_STATE)
        {
            /* Кнопка всё ещё зажата */
            if (Btn2HoldTick < HOLD_TIME_2SEC) Btn2HoldTick++;

            if ((Btn2HoldTick >= HOLD_TIME_2SEC) && (Btn2HoldHandled == 0))
            {
                /* 2-я функция: выбор следующего светодиода (1..6 по кругу) */
                SelectedLed++;
                if (SelectedLed > 6) SelectedLed = 1;
                Btn2HoldCount++;
                Btn2HoldHandled = 1;
            }
        }
        else
        {
            /* Кнопку отпустили */
            if (Btn2HoldHandled == 0)
            {
                /* 1-я функция: короткое нажатие меняет частоту выбранного светодиода */
                uint8_t idx = SelectedLed - 1;
                LedFreqMode[idx]++;
                if (LedFreqMode[idx] >= 3) LedFreqMode[idx] = 0;
                LedTick[idx] = 0;
                Btn2ShortCount++;
            }
            Btn2Pressed = 0;
            Btn2HoldTick = 0;
            Btn2DebounceTick = 0; // Защита от дребезга при отпускании
        }
    }

    /* Независимое мигание 6 светодиодов */
    for (uint8_t i = 0; i < 6; i++)
    {
        if (i < ActiveLedsCount)
        {
            LedTick[i]++;
            if (LedTick[i] >= HalfPeriodMs[LedFreqMode[i]])
            {
                LedTick[i] = 0;
                LedState[i] = !LedState[i];
            }
        }
        else
        {
            LedState[i] = 0;
            LedTick[i] = 0;
        }
    }

    /* Дублирование в отдельные переменные для STMViewer */
    Led1_State = LedState[0];
    Led2_State = LedState[1];
    Led3_State = LedState[2];
    Led4_State = LedState[3];
    Led5_State = LedState[4];
    Led6_State = LedState[5];

    Led1_Freq_x10 = FreqValue_x10[LedFreqMode[0]];
    Led2_Freq_x10 = FreqValue_x10[LedFreqMode[1]];
    Led3_Freq_x10 = FreqValue_x10[LedFreqMode[2]];
    Led4_Freq_x10 = FreqValue_x10[LedFreqMode[3]];
    Led5_Freq_x10 = FreqValue_x10[LedFreqMode[4]];
    Led6_Freq_x10 = FreqValue_x10[LedFreqMode[5]];
}

/* Обработчик Кнопки 1 (PC13 — встроенная синяя кнопка B1) */
void EXTI15_10_IRQHandler(void)
{
    if (READ_BIT(EXTI->PR, EXTI_PR_PR13) != RESET)
    {
        SET_BIT(EXTI->PR, EXTI_PR_PR13);

        if (Btn1DebounceTick >= DELAY_BUTTON_FILTER)
        {
            Btn1DebounceTick = 0;
            Btn1Count++;

            ActiveLedsCount++;
            if (ActiveLedsCount > 6) ActiveLedsCount = 0;
        }
    }
}

/* Обработчик Кнопки 2 (PA0 — внешняя кнопка) */
void EXTI0_IRQHandler(void)
{
    if (READ_BIT(EXTI->PR, EXTI_PR_PR0) != RESET)
    {
        SET_BIT(EXTI->PR, EXTI_PR_PR0);

        uint8_t pa0 = (READ_BIT(GPIOA->IDR, GPIO_IDR_ID0) != RESET) ? 1 : 0;

        /* Фиксируем только начало нажатия; отпускание и 2 сек отслеживает SysTick */
        if ((Btn2Pressed == 0) && (Btn2DebounceTick >= DELAY_BUTTON_FILTER) && (pa0 == BTN2_PRESSED_STATE))
        {
            Btn2Pressed = 1;
            Btn2HoldTick = 0;
            Btn2HoldHandled = 0;
            Btn2DebounceTick = 0;
        }
    }
}