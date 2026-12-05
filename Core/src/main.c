#include "init.h"

volatile uint8_t led_count = 0;
volatile uint8_t blink_mode[LED_COUNT] = {0};

static const uint16_t blink_half[3] = { 0, BLINK_SLOW_MS, BLINK_FAST_MS };

int main(void)
{
    GPIO_Init();
    LED_Write(0);

    uint8_t  btn_down    = 0;
    uint32_t press_start = 0;
    uint32_t last_change = 0;

    while (1)
    {
        uint32_t now = millis();

        
        uint8_t raw = BTN_IsPressed();
        if ((raw != btn_down) && ((now - last_change) >= DEBOUNCE_MS))
        {
            last_change = now;
            btn_down = raw;

            if (btn_down)
            {
                press_start = now;
            }
            else
            {
                uint32_t held = now - press_start;

                if (held >= VERY_LONG_MS)
                {
                    if ((led_count > 0) && (blink_mode[led_count - 1] > 0))
                        blink_mode[led_count - 1]--;
                }
                else if (held >= LONG_MS)
                {
                    if ((led_count > 0) && (blink_mode[led_count - 1] < 2))
                        blink_mode[led_count - 1]++;
                }
                else
                {
                    if (led_count >= LED_COUNT)
                    {
                        led_count = 0;
                        for (uint8_t i = 0; i < LED_COUNT; i++)
                            blink_mode[i] = 0;
                    }
                    else
                    {
                        led_count++;
                    }
                }
            }
        }


        uint8_t mask = 0;
        for (uint8_t i = 0; i < led_count; i++)
        {
            uint8_t on = 1;
            if (blink_mode[i] != 0)
            {
                if ((now / blink_half[blink_mode[i]]) & 1U)
                    on = 0;
            }
            if (on)
                mask |= (uint8_t)(1U << i);
        }
        LED_Write(mask);

        Tick_1ms();
    }
}