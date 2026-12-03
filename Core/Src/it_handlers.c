#include "it_handlers.h"

extern volatile uint32_t LedTick[6];
extern volatile uint8_t BtnTracking;
extern volatile uint32_t BtnHoldTime;
extern volatile uint8_t BtnEvent;
extern volatile uint8_t BtnSelectEvent;

// Служебные переменные для 1-й кнопки (PF0)
static uint8_t BtnHold4sDone = 0U;
static uint16_t ReleaseCount = 0U;
static uint16_t CooldownCount = 0U;

// Служебные переменные для 2-й кнопки (PF1 - выбор светодиода)
static uint8_t Btn2Tracking = 0U;
static uint16_t Btn2PressTime = 0U;
static uint16_t Btn2ReleaseCount = 0U;
static uint16_t Btn2CooldownCount = 0U;

// Обработчик системного таймера SysTick (вызывается каждую 1 мс)
void SysTick_Handler(void)
{
    // 1. Отсчитываем миллисекунды отдельно для каждого из 6 светодиодов
    for (uint8_t i = 0U; i < 6U; i++)
    {
        LedTick[i]++;
    }

    // 2. Обработка 1-й кнопки (PF0: клик / 2 сек / 4 сек)
    if (CooldownCount > 0U)
    {
        CooldownCount--;
    }

    if (BtnTracking == 1U)
    {
        if (READ_BIT(GPIOF->IDR, GPIO_IDR_ID0) != 0U)
        {
            // Кнопка всё ещё нажата — сбрасываем счетчик отпускания
            ReleaseCount = 0U;

            if (BtnHoldTime < 10000U)
            {
                BtnHoldTime++;
            }

            // 3-я функция срабатывает сразу при достижении 4 секунд (видно глазами)
            if (BtnHoldTime >= HOLD_TIME_4S && BtnHold4sDone == 0U)
            {
                BtnHold4sDone = 1U;
                BtnEvent = 3U;
            }
        }
        else
        {
            // На пине 0 — ждём 120 мс подряд, чтобы не реагировать на провал контакта
            ReleaseCount++;

            if (ReleaseCount >= BTN_RELEASE_MS)
            {
                BtnTracking = 0U;
                CooldownCount = BTN_COOLDOWN_MS;

                if (BtnHold4sDone == 0U)
                {
                    if (BtnHoldTime >= HOLD_TIME_2S)
                    {
                        BtnEvent = 2U; // Удержание 2..4 сек -> 2-я функция
                    }
                    else if (BtnHoldTime >= BTN_MIN_PRESS_MS)
                    {
                        BtnEvent = 1U; // Короткое нажатие -> 1-я функция
                    }
                }

                BtnHoldTime = 0U; // Сброс в 0 после отпускания для красивого графика
            }
        }
    }

    // 3. Обработка 2-й кнопки (PF1: выбор светодиода по кругу)
    if (Btn2CooldownCount > 0U)
    {
        Btn2CooldownCount--;
    }

    if (Btn2Tracking == 1U)
    {
        if (READ_BIT(GPIOF->IDR, GPIO_IDR_ID1) != 0U)
        {
            Btn2ReleaseCount = 0U;
            if (Btn2PressTime < 1000U)
            {
                Btn2PressTime++;
            }
        }
        else
        {
            Btn2ReleaseCount++;
            if (Btn2ReleaseCount >= BTN_RELEASE_MS)
            {
                Btn2Tracking = 0U;
                Btn2CooldownCount = BTN_COOLDOWN_MS;

                if (Btn2PressTime >= BTN_MIN_PRESS_MS)
                {
                    BtnSelectEvent = 1U; // Подтверждённое нажатие 2-й кнопки
                }
            }
        }
    }
}

// Обработчик внешнего прерывания от 1-й кнопки PF0 (передний фронт — нажатие)
void EXTI0_IRQHandler(void)
{
    SET_BIT(EXTI->PR, EXTI_PR_PR0); // Сброс флага прерывания 0-й линии

    if (BtnTracking == 0U && CooldownCount == 0U)
    {
        BtnTracking = 1U;
        BtnHoldTime = 0U;
        BtnHold4sDone = 0U;
        ReleaseCount = 0U;
    }
}

// Обработчик внешнего прерывания от 2-й кнопки PF1 (выбор светодиода по кругу)
void EXTI1_IRQHandler(void)
{
    SET_BIT(EXTI->PR, EXTI_PR_PR1); // Сброс флага прерывания 1-й линии

    if (Btn2Tracking == 0U && Btn2CooldownCount == 0U)
    {
        Btn2Tracking = 1U;
        Btn2PressTime = 0U;
        Btn2ReleaseCount = 0U;
    }
}
