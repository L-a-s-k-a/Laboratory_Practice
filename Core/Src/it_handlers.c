#include "it_handlers.h"

volatile uint32_t       system_time_ms = 0U;
volatile LED_State_t    leds = {
    .count      = 1U,
    .target     = 0U,
    .freq_band  = {0U, 0U, 0U, 0U, 0U, 0U},
    .freq_idx   = {0U, 0U, 0U, 0U, 0U, 0U},
    .state_mask = 0U
};

volatile Button_State_t btn1 = {false, 0U, false, false, 0U};
volatile Button_State_t btn2 = {false, 0U, false, false, 0U};

void SysTick_Handler(void)
{
    system_time_ms++;
}

void EXTI15_10_IRQHandler(void)
{
    uint32_t now = system_time_ms;

    /* Кнопка 1 (PE13) */
    if (READ_BIT(EXTI->PR, EXTI_PR_PR13) != 0)
    {
        SET_BIT(EXTI->PR, EXTI_PR_PR13);

        if ((now - btn1.last_debounce_ms) >= DEBOUNCE_MS)
        {
            btn1.last_debounce_ms = now;
            bool pressed = (READ_BIT(GPIOE->IDR, GPIO_IDR_ID13) != 0);

            if (pressed && !btn1.is_pressed)
            {
                btn1.is_pressed = true;
                btn1.press_start_ms = now;
                btn1.long_press_done = false;
            }
            else if (!pressed && btn1.is_pressed)
            {
                btn1.is_pressed = false;
                if (!btn1.long_press_done && ((now - btn1.press_start_ms) < LONG_PRESS_MS))
                {
                    btn1.short_press_pending = true;
                }
                btn1.long_press_done = false;
            }
        }
    }

    /* Кнопка 2 (PF14) */
    if (READ_BIT(EXTI->PR, EXTI_PR_PR14) != 0)
    {
        SET_BIT(EXTI->PR, EXTI_PR_PR14);

        if ((now - btn2.last_debounce_ms) >= DEBOUNCE_MS)
        {
            btn2.last_debounce_ms = now;
            bool pressed = (READ_BIT(GPIOF->IDR, GPIO_IDR_ID14) != 0);

            if (pressed && !btn2.is_pressed)
            {
                btn2.is_pressed = true;
                btn2.press_start_ms = now;
                btn2.long_press_done = false;
            }
            else if (!pressed && btn2.is_pressed)
            {
                btn2.is_pressed = false;
                if (!btn2.long_press_done && ((now - btn2.press_start_ms) < LONG_PRESS_MS))
                {
                    btn2.short_press_pending = true;
                }
                btn2.long_press_done = false;
            }
        }
    }
}