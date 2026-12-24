#include "init.h"

uint8_t current_mode = 0;

/* 0.5 Гц (2000) 2.0 с, 1.7 Гц (588) 0.588 , 2.2 Гц (455) c 0.455 c */
uint32_t mode1_periods[3] = {2000, 588, 455};
uint8_t mode1_freq_idx = 0;
uint8_t mode1_step = 0;
uint32_t mode1_last_tick = 0;

/*  0.3 Гц (1667) 3.33 с, 0.8 Гц (625) 1.25, 1.4 Гц (357) 0.714 */
uint32_t mode2_half_periods[3]   = {1667, 625, 357};
uint8_t mode2_freq_state[3]      = {1, 1, 1};
uint8_t mode2_freq_rising[3]     = {1, 1, 1};
uint32_t mode2_freq_last_tick[3] = {0, 0, 0};

uint8_t mode2_led_freq_idx[6] = {0, 0, 0, 0, 0, 0};
uint8_t mode2_active[6]       = {0, 0, 0, 0, 0, 0};
uint8_t mode2_next_led        = 0;
uint8_t selected_led          = 0;

int main(void) {
    RCC_Init();
    GPIO_Init();
    EXTI_Init();
    SysTick_Init();

    while (1) {
        if (btn1_pressed) {
            btn1_pressed = 0;
            current_mode = (current_mode + 1) % 2;
            Clear_All_LEDs();

            if (current_mode == 0) {
                mode1_step = 0;
                mode1_last_tick = sys_ticks;
            } else {
                mode2_next_led = 0;
                for (uint8_t f = 0; f < 3; f++) {
                    mode2_freq_state[f] = 1;
                    mode2_freq_rising[f] = 1;
                    mode2_freq_last_tick[f] = sys_ticks;
                }
                for (uint8_t i = 0; i < 6; i++) {
                    mode2_active[i] = 0;
                }
            }
        }

        if (btn2_pressed) {
            btn2_pressed = 0;
            if (current_mode == 0) {
                mode1_freq_idx = (mode1_freq_idx + 1) % 3;
                mode1_last_tick = sys_ticks;
            } else {
                mode2_led_freq_idx[selected_led] = (mode2_led_freq_idx[selected_led] + 1) % 3;
            }
        }

        if (btn3_pressed) {
            btn3_pressed = 0;
            selected_led = (selected_led + 1) % 6;
        }

        uint32_t now = sys_ticks;

        if (current_mode == 0) {
            if (now - mode1_last_tick >= mode1_periods[mode1_freq_idx]) {
                mode1_last_tick = now;
                Clear_All_LEDs();

                if (mode1_step == 0) {
                    Set_LED(2, 1); Set_LED(3, 1); // 3-й (PE4) и 4-й (PE5)
                } else if (mode1_step == 1) {
                    Set_LED(1, 1); Set_LED(4, 1); // 2-й (PE3) и 5-й (PE6)
                } else if (mode1_step == 2) {
                    Set_LED(0, 1); Set_LED(5, 1); // 1-й (PF9) и 6-й (PF8)
                }

                mode1_step = (mode1_step + 1) % 3;
            }
        } else {
            for (uint8_t f = 0; f < 3; f++) {
                if (now - mode2_freq_last_tick[f] >= mode2_half_periods[f]) {
                    mode2_freq_last_tick[f] = now;
                    mode2_freq_state[f] = !mode2_freq_state[f];
                    if (mode2_freq_state[f] == 1) {
                        mode2_freq_rising[f] = 1;
                    }
                }
            }

            for (uint8_t i = 0; i < 6; i++) {
                if (mode2_active[i] == 1) {
                    uint8_t f_idx = mode2_led_freq_idx[i];
                    Set_LED(i, mode2_freq_state[f_idx]);
                }
            }

            if (mode2_next_led < 6) {
                uint8_t next_f_idx = mode2_led_freq_idx[mode2_next_led];
                if (mode2_freq_rising[next_f_idx] == 1) {
                    mode2_active[mode2_next_led] = 1;
                    Set_LED(mode2_next_led, 1);
                    mode2_next_led++;
                }
            }

            for (uint8_t f = 0; f < 3; f++) {
                mode2_freq_rising[f] = 0;
            }
        }
    }
}
