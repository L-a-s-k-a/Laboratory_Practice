#include "it_handlers.h"

extern volatile uint32_t BlinkTickCount;
extern volatile uint8_t BtnPressed;
extern volatile uint32_t BtnHoldTime;
extern volatile uint32_t BtnEventTime;
extern volatile uint8_t BtnEventReady;

static uint16_t DebounceTickCount = DELAY_BUTTON_FILTER;

// Обработчик прерывания системного таймера SysTick (вызывается каждую 1 мс)
void SysTick_Handler(void)
{
    BlinkTickCount++;

    // Отсчет времени для подавления дребезга контактов
    if (DebounceTickCount < DELAY_BUTTON_FILTER)
    {
        DebounceTickCount++;
    }

    // Если кнопка сейчас нажата — считаем длительность удержания (в мс)
    if (BtnPressed == 1U)
    {
        if (BtnHoldTime < 10000U)
        {
            BtnHoldTime++;
        }

        // Защита от очень короткого клика (быстрее 50 мс), если спад пропустился фильтром дребезга
        if (DebounceTickCount >= DELAY_BUTTON_FILTER &&
            READ_BIT(GPIOC->IDR, GPIO_IDR_ID13) == 0U)
        {
            BtnPressed = 0U;
            BtnEventTime = BtnHoldTime;
            BtnEventReady = 1U;
        }
    }
}

// Обработчик внешнего прерывания от кнопки PC13 (нажатие и отпускание)
void EXTI15_10_IRQHandler(void)
{
    SET_BIT(EXTI->PR, EXTI_PR_PR13); // Сброс флага прерывания

    // Обрабатываем фронт, только если прошло время подавления дребезга
    if (DebounceTickCount >= DELAY_BUTTON_FILTER)
    {
        DebounceTickCount = 0U;

        if (READ_BIT(GPIOC->IDR, GPIO_IDR_ID13) != 0U)
        {
            // Нарастающий фронт — кнопка нажата
            BtnPressed = 1U;
            BtnHoldTime = 0U;
        }
        else if (BtnPressed == 1U)
        {
            // Спадающий фронт — кнопка отпущена
            BtnPressed = 0U;
            BtnEventTime = BtnHoldTime;
            BtnEventReady = 1U;
        }
    }
}
