#include "it_handlers.h"

volatile uint16_t GlobalTickCount = 0;
volatile uint8_t  BtnEvent = BTN_EVENT_NONE;
volatile uint8_t  BtnState = 0;

static volatile uint16_t ExternInterruptTickCount = DELAY_BUTTON_FILTER;
static volatile uint16_t BtnHoldTickCount = 0;
static volatile uint8_t  BtnHold4Handled = 0;
static volatile uint32_t DelayTickCount = 0;

static void ProcessButtonRelease(void)
{
    BtnState = 0U;

    /* Если 4-секундное удержание ещё не сработало, определяем короткое нажатие или 2-секундное */
    if (BtnHold4Handled == 0U)
    {
        if (BtnHoldTickCount >= HOLD_2S_TIME)
        {
            BtnEvent = BTN_EVENT_HOLD_2S;
        }
        else
        {
            BtnEvent = BTN_EVENT_SHORT;
        }
    }

    BtnHoldTickCount = 0U;
    BtnHold4Handled = 0U;
}

void SysTick_Handler(void)
{
    GlobalTickCount++;
    DelayTickCount++;

    /* Таймер фильтрации дребезга (остановлен на DELAY_BUTTON_FILTER, чтобы избежать переполнения) */
    if (ExternInterruptTickCount < DELAY_BUTTON_FILTER)
    {
        ExternInterruptTickCount++;

        /* По истечении 50 мс сверяем логическое состояние с фактическим уровнем на PC13 */
        if (ExternInterruptTickCount == DELAY_BUTTON_FILTER)
        {
            uint8_t pinHigh = (READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_13) != 0U) ? 1U : 0U;

            if ((BtnState != 0U) && (pinHigh == 0U))
            {
                ProcessButtonRelease();
            }
            else if ((BtnState == 0U) && (pinHigh != 0U))
            {
                BtnState = 1U;
                BtnHoldTickCount = 0U;
                BtnHold4Handled = 0U;
            }
        }
    }

    /* Измерение длительности удержания нажатой кнопки */
    if (BtnState != 0U)
    {
        if (BtnHoldTickCount < HOLD_4S_TIME)
        {
            BtnHoldTickCount++;
        }

        /* По достижении 4 секунд сразу активируем 3-ю функцию */
        if ((BtnHoldTickCount >= HOLD_4S_TIME) && (BtnHold4Handled == 0U))
        {
            BtnHold4Handled = 1U;
            BtnEvent = BTN_EVENT_HOLD_4S;
        }
    }
}

void EXTI15_10_IRQHandler(void)
{
    if (READ_BIT(EXTI->PR, EXTI_PR_PR13) != 0U)
    {
        SET_BIT(EXTI->PR, EXTI_PR_PR13); // Сброс флага прерывания записью '1'

        if (ExternInterruptTickCount >= DELAY_BUTTON_FILTER)
        {
            ExternInterruptTickCount = 0U; // Запуск окна подавления дребезга

            if (READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_13) != 0U)
            {
                /* Нажатие кнопки (нарастающий фронт) */
                if (BtnState == 0U)
                {
                    BtnState = 1U;
                    BtnHoldTickCount = 0U;
                    BtnHold4Handled = 0U;
                }
            }
            else
            {
                /* Отпускание кнопки (спадающий фронт) */
                if (BtnState != 0U)
                {
                    ProcessButtonRelease();
                }
            }
        }
    }
}

void User_Delay(uint32_t delay)
{
    DelayTickCount = 0U;
    while (DelayTickCount < delay) {}
}