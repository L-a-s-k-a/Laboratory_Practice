#include "init.h"

// Наблюдаемые переменные STMViewer
volatile uint32_t enabled_count = 0;
volatile uint32_t turn_on = 1;
volatile uint32_t led_state[3];
volatile uint32_t button_pressed[2];

static bool new_press(unsigned i, bool raw)
{
    static unsigned ticks[2];
    if (raw == button_pressed[i]) {
        ticks[i] = 0;
        return false;
    }
    if (++ticks[i] < 20U) return false;
    ticks[i] = 0;
    button_pressed[i] = raw;
    return raw; // событие только при нажатии
}

static void poll_buttons(uint32_t inputs)
{
    if (new_press(1, (inputs & (1U<<7)) == 0U))
        turn_on = !turn_on;
    if (!new_press(0, (inputs & (1U<<6)) == 0U)) return;

    unsigned i;
    if (turn_on) {
        if (enabled_count == 3U) return;
        i = enabled_count++;
    } else {
        if (enabled_count == 0U) return;
        i = --enabled_count;
    }
    led_state[i] = turn_on;
    led_write(i, turn_on);
}

int main(void)
{
    hardware_init();
    while (1) {
        if (SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk)
            poll_buttons(GPIOD->IDR);
    }
}
