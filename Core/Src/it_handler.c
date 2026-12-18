#include "it_handler.h"
#define DEBOUNCE_MS 20u
#define LONG_PRESS_MS 2000u
/* Частоты в десятых долях герца: 3 означает 0.3 Гц. */
static const uint32_t frequencies[3][3] = {{3,10,14}, {4,12,17}, {5,16,19}};
volatile uint32_t enabled_count, selected_led, frequency_range;
volatile uint32_t led_enabled[LED_COUNT], led_state[LED_COUNT];
volatile uint32_t led_frequency_x10[LED_COUNT];
volatile uint32_t button_pressed[BUTTON_COUNT], button_hold_ms[BUTTON_COUNT];
volatile uint32_t button_last_ms[BUTTON_COUNT], button_last_event[BUTTON_COUNT];
volatile uint32_t selected_frequency_x10;
/* Отдельные скалярные переменные для STMViewer. */
volatile uint32_t led1_state, led2_state, led3_state;
volatile uint32_t led4_state, led5_state, led6_state;
volatile uint32_t btn1_pressed, btn2_pressed;
volatile uint32_t btn1_hold_ms, btn2_hold_ms;
volatile uint32_t btn1_last_ms, btn2_last_ms;
static volatile uint32_t *const viewer_led[LED_COUNT] = {
    &led1_state, &led2_state, &led3_state,
    &led4_state, &led5_state, &led6_state
};

static void viewer_buttons_update(void)
{
    btn1_pressed = button_pressed[0];
    btn2_pressed = button_pressed[1];
    btn1_hold_ms = button_hold_ms[0];
    btn2_hold_ms = button_hold_ms[1];
    btn1_last_ms = button_last_ms[0];
    btn2_last_ms = button_last_ms[1];
}

static uint32_t phase[LED_COUNT];
typedef struct { uint32_t debounce; bool long_done; } Button;
static Button button[BUTTON_COUNT];

static void set_led(uint32_t i, bool on)
{
    led_state[i] = on;
    led_write(i, on);
    *viewer_led[i] = on;
}

void logic_init(void)
{
    enabled_count = 0; selected_led = 1; frequency_range = 1;
    selected_frequency_x10 = 3;
    for (uint32_t i = 0; i < LED_COUNT; ++i) {
        led_enabled[i] = 0; led_frequency_x10[i] = 3;
        phase[i] = 0; set_led(i, false);
    }
    for (uint32_t i = 0; i < BUTTON_COUNT; ++i) {
        button[i] = (Button){0, false};
        button_pressed[i] = button_hold_ms[i] = button_last_ms[i] = button_last_event[i] = 0;
    }
    viewer_buttons_update();
}

static void long_press(uint32_t i)
{
    if (i == 0u) {
        /* BTN1: включить следующий LED, либо выключить все после шестого. */
        if (enabled_count == LED_COUNT) {
            for (uint32_t n = 0; n < LED_COUNT; ++n) {
                led_enabled[n] = 0; phase[n] = 0; set_led(n, false);
            }
            enabled_count = 0;
        } else {
            uint32_t n = enabled_count;
            led_enabled[n] = 1; phase[n] = 0; set_led(n, true);
            ++enabled_count;
        }
    } else {
        /* BTN2: выбрать следующий LED для настройки, 6 -> 1. */
        selected_led = selected_led % LED_COUNT + 1u;
        selected_frequency_x10 = led_frequency_x10[selected_led - 1u];
    }
}

static void short_press(uint32_t i)
{
    if (i == 0u) {
        uint32_t n = selected_led - 1u;
        const uint32_t *range = frequencies[frequency_range - 1u];
        uint32_t next = 0;
        /* Если текущей частоты нет в новом диапазоне, взять первую. */
        for (uint32_t k = 0; k < 3u; ++k) {
            if (led_frequency_x10[n] == range[k]) { next = (k + 1u) % 3u; break; }
        }
        led_frequency_x10[n] = range[next];
        selected_frequency_x10 = range[next];
        phase[n] = 0;
        if (led_enabled[n]) set_led(n, true);
    } else {
        /* BTN2: 1 -> 2 -> 3 -> 1. Уже заданные частоты не меняются. */
        frequency_range = frequency_range % 3u + 1u;
    }
}

void buttons_tick(void)
{
    for (uint32_t i = 0; i < BUTTON_COUNT; ++i) {
        Button *b = &button[i];
        bool raw = button_read(i);
        if (raw != (button_pressed[i] != 0u)) {
            if (++b->debounce >= DEBOUNCE_MS) {
                b->debounce = 0;
                button_pressed[i] = raw;
                if (raw) {
                    button_hold_ms[i] = 0;
                    b->long_done = false;
                } else {
                    button_last_ms[i] = button_hold_ms[i];
                    if (!b->long_done) {
                        short_press(i);
                        button_last_event[i] = 1;
                    }
                    button_hold_ms[i] = 0;
                }
                continue;
            }
        } else b->debounce = 0;
        if (button_pressed[i]) {
            if (button_hold_ms[i] != UINT32_MAX) ++button_hold_ms[i];
            if (!b->long_done && button_hold_ms[i] >= LONG_PRESS_MS) {
                long_press(i);
                button_last_event[i] = 2;
                b->long_done = true; /* одно событие на удержание */
            }
        }
    }
    viewer_buttons_update();
}

void leds_tick(void)
{
    for (uint32_t i = 0; i < LED_COUNT; ++i) {
        if (!led_enabled[i]) continue;
        /* Два переключения за период. При f_x10=3: 6/10000 на каждый 1 мс. */
        phase[i] += 2u * led_frequency_x10[i];
        if (phase[i] >= 10000u) {
            phase[i] -= 10000u;
            set_led(i, !led_state[i]);
        }
    }
}

/* TIM2: обработка кнопок, 1 мс. */
void TIM2_IRQHandler(void)
{
    if (timer2_take_update()) buttons_tick();
}

/* TIM3: независимое мигание LED, 1 мс. */
void TIM3_IRQHandler(void)
{
    if (timer3_take_update()) leds_tick();
}
