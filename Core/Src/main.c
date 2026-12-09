#include "init.h"

/* Переменные состояния гирлянды */
uint8_t current_mode = 0; // 0 - Режим 1, 1 - Режим 2

// Режим 1: периоды для частот 0.5 Гц (2000 мс), 1.7 Гц (588 мс), 2.2 Гц (455 мс)
const uint32_t MODE1_PERIODS[3] = {2000, 588, 455};
uint8_t mode1_freq_idx = 0;
uint8_t mode1_step = 0;
uint32_t mode1_last_tick = 0;

// Режим 2: полупериоды для частот 0.3 Гц (1667 мс), 0.8 Гц (625 мс), 1.4 Гц (357 мс)
const uint32_t MODE2_HALF_PERIODS[3] = {1667, 625, 357};
uint8_t mode2_led_freq_idx[6] = {0, 0, 0, 0, 0, 0};
uint8_t mode2_led_state[6]    = {0, 0, 0, 0, 0, 0};
uint32_t mode2_last_tick[6]   = {0, 0, 0, 0, 0, 0};
uint8_t selected_led = 0;

int main(void) {
    /* Вызов функций инициализации */
    RCC_Init();
    GPIO_Init();
    EXTI_Init();
    SysTick_Init();

    while (1) {
        /* 1. Обработка флагов нажатия кнопок из прерываний EXTI */
        if (btn1_pressed) {
            btn1_pressed = 0;
            current_mode = (current_mode + 1) % 2;
            Clear_All_LEDs();
            for (uint8_t i = 0; i < 6; i++) {
                mode2_led_state[i] = 0;
                mode2_last_tick[i] = sys_ticks;
            }
            mode1_step = 0;
            mode1_last_tick = sys_ticks;
        }

        if (btn2_pressed) {
            btn2_pressed = 0;
            if (current_mode == 0) {
                mode1_freq_idx = (mode1_freq_idx + 1) % 3;
            } else {
                mode2_led_freq_idx[selected_led] = (mode2_led_freq_idx[selected_led] + 1) % 3;
            }
        }

        if (btn3_pressed) {
            btn3_pressed = 0;
            selected_led = (selected_led + 1) % 6;
        }

        /* 2. Выполнение текущего режима работы гирлянды */
        uint32_t now = sys_ticks;

        if (current_mode == 0) {
            /* РЕЖИМ 1: пары (3,4) -> (2,5) -> (1,6) */
            if (now - mode1_last_tick >= MODE1_PERIODS[mode1_freq_idx]) {
                mode1_last_tick = now;
                Clear_All_LEDs();

                if (mode1_step == 0) {
                    Set_LED(2, 1); Set_LED(3, 1); // 3-й и 4-й
                } else if (mode1_step == 1) {
                    Set_LED(1, 1); Set_LED(4, 1); // 2-й и 5-й
                } else if (mode1_step == 2) {
                    Set_LED(0, 1); Set_LED(5, 1); // 1-й и 6-й
                }

                mode1_step = (mode1_step + 1) % 3;
            }
        } else {
            /* РЕЖИМ 2: независимое мерцание каждого светодиода */
            for (uint8_t i = 0; i < 6; i++) {
                uint8_t f_idx = mode2_led_freq_idx[i];
                if (now - mode2_last_tick[i] >= MODE2_HALF_PERIODS[f_idx]) {
                    mode2_last_tick[i] = now;
                    mode2_led_state[i] = !mode2_led_state[i];
                    Set_LED(i, mode2_led_state[i]);
                }
            }
        }
    }
}
