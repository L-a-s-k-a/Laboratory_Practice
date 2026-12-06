// версия main.c для 3 версий кода
#include "init.h"
#include "main.h"
#define DEBOUNCE_MS    20   // подавление дребезга контактов 
#define PRESS_PERIOD   5   // смена режима порта — каждое 5-е нажатие кнопки 2 
#define SEQ_LED_COUNT  3    // в поочерёдном цикле участвуют LED2..LED4 
#define SETTLE_MS      100  // пауза после смены режима

// Одно срабатывание на нажатие: фронт «отпущено -> нажато» с антидребезгом 
uint8_t press_event(uint8_t num, uint8_t *held) {
    if (btn_pressed(num)) {
        if (!*held) {
            delay_ms(DEBOUNCE_MS);
            if (btn_pressed(num)) {
                *held = 1;
                return 1;
            }
        }
    } else {
        *held = 0;
    }
    return 0;
}

// Применение состояния цикла к светодиодам 2..4 
void apply_seq(uint8_t seq) {
    for (uint8_t i = 1; i <= SEQ_LED_COUNT; i++) {
        if (seq >= i) led_on((uint8_t)(i + 1));
        else          led_off((uint8_t)(i + 1));
    }
}

int main(void) {
    uint8_t seq       = 0;   // сколько светодиодов из LED2..LED4 горит (0..3) 
    uint8_t override  = 0;   // 1: PB3 = выход, светодиод 1 горит */
    uint8_t press_cnt = 0;   // счётчик нажатий кнопки 2 */
    uint8_t held1 = 0, held2 = 0;
    uint8_t wait_release1 = 1;  // требовать явно прочитанного «отпущено» до первого нажатия 

    GPIO_Ini();

        while (1) {
        // Кнопка 2: каждое 5-е нажатие переключает режим порта PB3 
        if (press_event(2, &held2)) {
            press_cnt++;
            if (press_cnt >= PRESS_PERIOD) {
                press_cnt = 0;
                override = (uint8_t)!override;
                if (override) led_on(1);    
                else          led_off(1);
                delay_ms(SETTLE_MS);
                wait_release1 = 1;
                held1 = btn_pressed(1);
            }
        }

        // Кнопка 1: поочерёдное включение LED2..LED4, только в режиме 1 
        if (!override) {
            if (wait_release1) {
                if (!btn_pressed(1)) {
                    wait_release1 = 0;     // узел установился, кнопка отпущена — разрешаем работу 
                }
            } else if (press_event(1, &held1)) {
                seq++;
                if (seq > SEQ_LED_COUNT) {
                    seq = 0;
                }
                apply_seq(seq);
            }
        }
    }
}

//версия файла main.c для доп задания

/*

#include "main.h"

int main(void)
{
    uint8_t count  = 0;            // сколько светодиодов горит: 0..4 
    uint8_t bright = BRIGHT_START;  // яркость: 1..4 (25..100 %) 
    GPIO_Ini();
    while(1)
    {
        btn_event(1,&count,&bright);
        btn_event(2,&count,&bright);
        pwm_tick(count, bright);
    }
}

*/

