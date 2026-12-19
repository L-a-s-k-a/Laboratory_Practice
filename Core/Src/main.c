#include "init.h"

enum {
    PHASE_PERIOD = 10000,
    HALF_PERIOD = PHASE_PERIOD / 2
};

typedef struct {
    uint16_t phase[LED_COUNT];
    uint16_t pair_phase;
    uint8_t blink_rate[LED_COUNT];
    uint8_t active_leds;
    uint8_t pair_rate;
    uint8_t pair;
    uint8_t selected;
    uint8_t independent;
} Garland;

static Garland garland;

/* Приращения фазы за 1 мс. Частоты заданы в десятых долях герца. */
static const uint8_t pair_rates[] = {5, 17, 22};
static const uint8_t blink_rates[] = {3, 8, 14};
static const uint8_t pairs[] = {0x0C, 0x12, 0x21};  /* 3+4, 2+5, 1+6 */

/* Сигналы для графиков MCUViewer. */
volatile uint8_t led1_state, led2_state, led3_state;
volatile uint8_t led4_state, led5_state, led6_state;
volatile uint8_t mode, selected_led, active_led_count;
volatile uint32_t button1_count, button2_count, button3_count;

static void garland_press(Garland *state, uint8_t button)
{
    switch (button) {
    case MODE_BUTTON:    /* К1: переключить режим. */
        ++button1_count;
        state->independent = !state->independent;
        
        if (!state->independent) {
            /* Возврат в 1-й (парный) режим: начинаем с первой пары */
            state->pair = 0;
            state->pair_phase = 0;
        } else if (state->active_leds == 0) {
            /* Самое первое включение 2-го режима: запускаем 1-й LED на мин. частоте */
            state->active_leds = 1;
            state->selected = 0;
            state->phase[0] = 0;
            state->blink_rate[0] = 0; /* 0 = индекс минимальной частоты (0,3 Гц) */
        }
        /* Если state->active_leds > 0, старые настройки и частоты сохраняются автоматически */
        break;

    case RATE_BUTTON:    /* К2: изменить частоту. */
        ++button2_count;
        if (!state->independent) {
            state->pair_rate = (state->pair_rate + 1u) % 3u;
        } else if (state->active_leds > 0) {
            uint8_t *rate = &state->blink_rate[state->selected];
            *rate = (*rate + 1u) % 3u;
        }
        break;

    case SELECT_BUTTON:  /* К3: добавить LED, затем выбирать уже включённые. */
        ++button3_count;
        if (state->independent) {
            if (state->active_leds < LED_COUNT) {
                const unsigned led = state->active_leds++;
                state->selected = led;
                state->phase[led] = 0;
                state->blink_rate[led] = 0;  /* Новый LED начинает мигать на 0,3 Гц. */
            } else {
                state->selected = (state->selected + 1u) % LED_COUNT;
            }
        }
        break;
    }
}


static void garland_tick(Garland *state)
{
    if (!state->independent) {
        state->pair_phase += pair_rates[state->pair_rate];
        if (state->pair_phase >= PHASE_PERIOD) {
            state->pair_phase -= PHASE_PERIOD;
            state->pair = (state->pair + 1u) % 3u;
        }
        return;
    }

    for (unsigned i = 0; i < state->active_leds; ++i) {
        state->phase[i] += blink_rates[state->blink_rate[i]];
        if (state->phase[i] >= PHASE_PERIOD) {
            state->phase[i] -= PHASE_PERIOD;
        }
    }
}

static uint8_t garland_leds(const Garland *state)
{
    if (!state->independent) {
        return pairs[state->pair];
    }

    uint8_t mask = 0;
    for (unsigned i = 0; i < state->active_leds; ++i) {
        if (state->phase[i] < HALF_PERIOD) {
            mask |= 1u << i;
        }
    }
    return mask;
}

static void publish_outputs(const Garland *state)
{
    const uint8_t mask = garland_leds(state);
    LED_WriteMask(mask);

    led1_state = (mask >> 0) & 1u;
    led2_state = (mask >> 1) & 1u;
    led3_state = (mask >> 2) & 1u;
    led4_state = (mask >> 3) & 1u;
    led5_state = (mask >> 4) & 1u;
    led6_state = (mask >> 5) & 1u;
    mode = state->independent ? 2u : 1u;
    active_led_count = state->active_leds;
    selected_led = active_led_count > 0 ? state->selected + 1u : 0u;
}

int main(void)
{
    __disable_irq();
    RCC_Config();
    GPIO_Config();
    EXTI_Config();

    if (SysTick_Init_Config() != 0u) {
        for (;;) {
            __WFI();
        }
    }

    uint32_t last_tick = global_tick_count;
    publish_outputs(&garland);
    __enable_irq();

    for (;;) {
        const uint32_t now = global_tick_count;
        if (now == last_tick) {
            __WFI();
            continue;
        }

        const uint32_t elapsed = now - last_tick;
        last_tick = now;
        for (uint32_t tick = 0; tick < elapsed; ++tick) {
            garland_tick(&garland);
        }

        const uint8_t pressed = Buttons_ReadPressed(now);
        for (uint8_t button = 0; button < BUTTON_COUNT; ++button) {
            if (pressed & (1u << button)) {
                garland_press(&garland, button);
            }
        }

        publish_outputs(&garland);
    }
}
