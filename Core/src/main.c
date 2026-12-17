#include "init.h"
#include <stdbool.h>

enum { DEBOUNCE_MS = 20, HOLD_MS = 2000 };
enum { RANGE_COUNT = 3, FREQ_COUNT = 3, HALF_PHASE = 10000 };

/* Частоты в десятых долях герца: 4 означает 0,4 Гц. */
static const uint8_t frequencies[RANGE_COUNT][FREQ_COUNT] = {
    { 4, 13, 20 },
    { 6, 16, 22 },
    { 8, 19, 25 }
};

typedef struct {
    uint16_t phase;
    uint8_t frequency10;
    bool on;
} Led;

typedef struct {
    uint32_t stable_ms;
    uint32_t held_ms;
    bool raw;
    bool pressed;
} Button;

static struct {
    Led leds[LED_COUNT];
    Button buttons[BUTTON_COUNT];
    volatile uint32_t now_ms;
    uint8_t enabled;
    uint8_t selected;
    uint8_t range;
} garland;

typedef enum { NO_EVENT, SHORT_PRESS, LONG_PRESS } ButtonEvent;

static ButtonEvent read_button(Button *button, bool level, bool edge)
{
    ButtonEvent event = NO_EVENT;

    /* Счётчик останавливается на 2000, поэтому долгое нажатие срабатывает один раз. */
    if (button->pressed && button->held_ms < HOLD_MS) {
        ++button->held_ms;
        if (button->held_ms == HOLD_MS) {
            event = LONG_PRESS;
        }
    }

    /* Новый уровень считаем устойчивым после 20 мс без переключений. */
    if (level != button->raw || edge) {
        button->raw = level;
        button->stable_ms = 0;
    } else if (button->stable_ms < DEBOUNCE_MS) {
        ++button->stable_ms;
    }

    if (button->stable_ms == DEBOUNCE_MS && level != button->pressed) {
        button->pressed = level;
        if (level) {
            button->held_ms = 0;
        } else if (button->held_ms < HOLD_MS) {
            event = SHORT_PRESS;
        }
    }

    return event;
}

static void add_led(void)
{
    if (garland.enabled < LED_COUNT) {
        Led *led = &garland.leds[garland.enabled];
        led->phase = 0;
        led->on = true;
        ++garland.enabled;
    } else {
        garland.enabled = 0;
        for (unsigned i = 0; i < LED_COUNT; ++i) {
            garland.leds[i].on = false;
        }
    }
}

static void change_frequency(void)
{
    Led *led = &garland.leds[garland.selected];
    const uint8_t *range = frequencies[garland.range];
    uint8_t next = range[0];

    for (unsigned i = 0; i < FREQ_COUNT; ++i) {
        if (led->frequency10 == range[i]) {
            next = range[(i + 1) % FREQ_COUNT];
            break;
        }
    }

    led->frequency10 = next;
    led->phase = 0;
    led->on = garland.selected < garland.enabled;
}

void SysTick_Handler(void)
{
    ++garland.now_ms;

    /* Раз в миллисекунду обновляем фазу. По достижении полупериода меняем уровень. */
    for (unsigned i = 0; i < garland.enabled; ++i) {
        Led *led = &garland.leds[i];
        led->phase += 2u * led->frequency10;
        if (led->phase >= HALF_PHASE) {
            led->phase -= HALF_PHASE;
            led->on = !led->on;
        }
    }

    uint8_t edges = BTN_GetEdges();
    uint8_t levels = BTN_GetLevels();

    /* Внешняя кнопка B2 на A3 выбирает светодиод или диапазон. */
    ButtonEvent b2 = read_button(&garland.buttons[1], levels & BUTTON_2,
                                edges & BUTTON_2);
    if (b2 == SHORT_PRESS) {
        garland.selected = (garland.selected + 1) % LED_COUNT;
    } else if (b2 == LONG_PRESS) {
        garland.range = (garland.range + 1) % RANGE_COUNT;
    }

    /* Штатная кнопка B1 добавляет светодиод или переключает его частоту. */
    ButtonEvent b1 = read_button(&garland.buttons[0], levels & BUTTON_1,
                                edges & BUTTON_1);
    if (b1 == SHORT_PRESS) {
        add_led();
    } else if (b1 == LONG_PRESS) {
        change_frequency();
    }

    uint8_t mask = 0;
    for (unsigned i = 0; i < garland.enabled; ++i) {
        if (garland.leds[i].on) {
            mask |= 1u << i;
        }
    }
    LED_Write(mask);
}

int main(void)
{
    for (unsigned i = 0; i < LED_COUNT; ++i) {
        garland.leds[i].frequency10 = frequencies[0][0];
    }

    Board_Init();

    for (;;) {
        __NOP();
    }
}