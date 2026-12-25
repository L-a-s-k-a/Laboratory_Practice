#include "init.h"
#include "it_handlers.h"

/* Полупериоды мерцания в мс: T_half = 500 / f */
static const uint16_t half_periods_ms[3][3] = {
    {1667U, 500U, 357U}, // Диапазон 0: 0.3 Гц, 1.0 Гц, 1.4 Гц
    {1250U, 417U, 294U}, // Диапазон 1: 0.4 Гц, 1.2 Гц, 1.7 Гц
    {1000U, 313U, 263U}  // Диапазон 2: 0.5 Гц, 1.6 Гц, 1.9 Гц
};

/* Отдельные переменные фаз (0/1) для каждого светодиода в MCUViewer */
uint8_t led1_phase = 0U; // PE11
uint8_t led2_phase = 0U; // PD15
uint8_t led3_phase = 0U; // PD14
uint8_t led4_phase = 0U; // PA7
uint8_t led5_phase = 0U; // PA6
uint8_t led6_phase = 0U; // PA5

int main(void)
{
    RCC_Init();
    GPIO_Ini();
    EXTI_ITR_Ini();
    SysTick_Init();

    uint32_t last_toggle_ms[6] = {0U, 0U, 0U, 0U, 0U, 0U};
    bool     led_on[6]        = {false, false, false, false, false, false};

    while (1)
    {
        uint32_t now = system_time_ms;

        /* Удержание кнопки 1 >= 2 с: срабатывает сразу, меняет число включённых LED (0..6) */
        if (btn1.is_pressed && !btn1.long_press_done && ((now - btn1.press_start_ms) >= LONG_PRESS_MS))
        {
            btn1.long_press_done = true;
            leds.count = (leds.count < 6U) ? (uint8_t)(leds.count + 1U) : 0U;
        }

        /* Короткое нажатие кнопки 1: меняет частоту у выбранного LED */
        if (btn1.short_press_pending)
        {
            btn1.short_press_pending = false;
            leds.freq_idx[leds.target] = (uint8_t)((leds.freq_idx[leds.target] + 1U) % 3U);
        }

        /* Удержание кнопки 2 >= 2 с: срабатывает сразу, меняет выбранный LED (0..5) */
        if (btn2.is_pressed && !btn2.long_press_done && ((now - btn2.press_start_ms) >= LONG_PRESS_MS))
        {
            btn2.long_press_done = true;
            leds.target = (uint8_t)((leds.target + 1U) % 6U);
        }

        /* Короткое нажатие кнопки 2: меняет диапазон частот ТОЛЬКО у выбранного LED */
        if (btn2.short_press_pending)
        {
            btn2.short_press_pending = false;
            leds.freq_band[leds.target] = (uint8_t)((leds.freq_band[leds.target] + 1U) % 3U);
        }

        uint8_t count    = leds.count;
        uint8_t led_mask = 0U;

        for (uint8_t i = 0U; i < 6U; i++)
        {
            if (i < count)
            {
                uint16_t half_period = half_periods_ms[leds.freq_band[i]][leds.freq_idx[i]];
                if ((now - last_toggle_ms[i]) >= half_period)
                {
                    last_toggle_ms[i] = now;
                    led_on[i] = !led_on[i];
                }

                if (led_on[i])
                {
                    led_mask |= (uint8_t)(1U << i);
                }
            }
            else
            {
                led_on[i] = false;
                last_toggle_ms[i] = now;
            }
        }

        leds.state_mask = led_mask;

        led1_phase = (led_mask & 0x01U) ? 1U : 0U;
        led2_phase = (led_mask & 0x02U) ? 1U : 0U;
        led3_phase = (led_mask & 0x04U) ? 1U : 0U;
        led4_phase = (led_mask & 0x08U) ? 1U : 0U;
        led5_phase = (led_mask & 0x10U) ? 1U : 0U;
        led6_phase = (led_mask & 0x20U) ? 1U : 0U;

        GPIOE->BSRR = (led_mask & 0x01U) ? GPIO_BSRR_BS11 : GPIO_BSRR_BR11; // LED 1: PE11

        GPIOD->BSRR = ((led_mask & 0x02U) ? GPIO_BSRR_BS15 : GPIO_BSRR_BR15) | // LED 2: PD15
                      ((led_mask & 0x04U) ? GPIO_BSRR_BS14 : GPIO_BSRR_BR14);  // LED 3: PD14

        GPIOA->BSRR = ((led_mask & 0x08U) ? GPIO_BSRR_BS7  : GPIO_BSRR_BR7)  | // LED 4: PA7
                      ((led_mask & 0x10U) ? GPIO_BSRR_BS6  : GPIO_BSRR_BR6)  | // LED 5: PA6
                      ((led_mask & 0x20U) ? GPIO_BSRR_BS5  : GPIO_BSRR_BR5);   // LED 6: PA5
    }
}