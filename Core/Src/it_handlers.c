#include "it_handlers.h"

extern volatile uint32_t LedTick[6];
extern volatile uint8_t BtnTracking;
extern volatile uint32_t BtnHoldTime;
extern volatile uint8_t BtnEvent;

static uint8_t BtnHold4sDone = 0U;
static uint16_t ReleaseCount = 0U;
static uint16_t CooldownCount = 0U;

// Обработчик системного таймера SysTick (вызывается каждую 1 мс)
void SysTick_Handler(void)
{
    // 1. Отсчитываем миллисекунды отдельно для каждого из 6 светодиодов
    for (uint8_t i = 0U; i < 6U; i++)
    {
        LedTick[i]++;
    }

    // 2. Пауза после отпускания кнопки, чтобы дребезг не вызвал повторное нажатие
    if (CooldownCount > 0U)
    {
        CooldownCount--;
    }

    // 3. Контроль удержания и отпускания кнопки PF0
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
            // На пине 0 — ждём 120 мс подряд, чтобы не реагировать на кратковременный провал контакта
            ReleaseCount++;

            if (ReleaseCount >= BTN_RELEASE_MS)
            {
                BtnTracking = 0U;
                CooldownCount = BTN_COOLDOWN_MS;

                // Если 3-я функция (4 с) на этом удержании не срабатывала — проверяем 2-ю и 1-ю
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
            }
        }
    }
}

// Обработчик внешнего прерывания от кнопки PF0 (передний фронт — нажатие)
void EXTI0_IRQHandler(void)
{
    SET_BIT(EXTI->PR, EXTI_PR_PR0); // Сброс флага прерывания

    // Запускаем отслеживание, только если кнопка ещё не нажата и прошла защитная пауза
    if (BtnTracking == 0U && CooldownCount == 0U)
    {
        BtnTracking = 1U;
        BtnHoldTime = 0U;
        BtnHold4sDone = 0U;
        ReleaseCount = 0U;
    }
}
