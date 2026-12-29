#include "init.h"

/*
 Доп задание:
 кнопка 1 включает светодиоды по очереди, после 6го начинается заново
 кнопка 2 увеличивает режим частоты мерцания, после 4го режима включается первый
 кнопка 3 уменьшает режим частоты мерцания, после первого режима включается 4й
*/

// глобальные чтобы смотреть в STMViewer
int dop_led = 0;        // номер светодиода который мигает (0 - никакой)
int dop_mode = 1;       // режим частоты 1-4
int dop_state = 0;      // светодиод сейчас горит или нет

// выключить все светодиоды
void leds_off(void) {
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR9);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR11);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR14);
    SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR15);
}

// включить светодиод с номером num
void led_on(int num) {
    if (num == 1) {
        SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    }
    else if (num == 2) {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS9);
    }
    else if (num == 3) {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS11);
    }
    else if (num == 4) {
        SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS14);
    }
    else if (num == 5) {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS13);
    }
    else if (num == 6) {
        SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS15);
    }
}

void dop_zadanie(void) {

    int btn1_flag = 0;      // кнопка 1 удерживается
    int btn2_flag = 0;      // кнопка 2 удерживается
    int btn3_flag = 0;      // кнопка 3 удерживается
    int blink_count = 0;    // счетчик для мерцания
    int period = 0;         // через сколько проходов цикла переключать светодиод

    leds_off();

    while (1) {

        // кнопка 1 - следующий светодиод
        if (BUTTON_1 != 0) {
            if (btn1_flag == 0) {
                delay(TIME_DELAY);
                btn1_flag = 1;
                dop_led++;
                if (dop_led > 6) {
                    dop_led = 1;   // после 6го снова первый
                }
                blink_count = 0;
                dop_state = 1;
            }
        }
        else if (btn1_flag == 1) {
            delay(TIME_DELAY);
            btn1_flag = 0;   // кнопку отпустили
        }

        // кнопка 2 - режим частоты +1
        if (BUTTON_2 != 0) {
            if (btn2_flag == 0) {
                delay(TIME_DELAY);
                btn2_flag = 1;
                dop_mode++;
                if (dop_mode > 4) {
                    dop_mode = 1;   // после 4го первый
                }
            }
        }
        else if (btn2_flag == 1) {
            delay(TIME_DELAY);
            btn2_flag = 0;
        }

        // кнопка 3 - режим частоты -1
        if (BUTTON_3 != 0) {
            if (btn3_flag == 0) {
                delay(TIME_DELAY);
                btn3_flag = 1;
                dop_mode--;
                if (dop_mode < 1) {
                    dop_mode = 4;   // после первого четвертый
                }
            }
        }
        else if (btn3_flag == 1) {
            delay(TIME_DELAY);
            btn3_flag = 0;
        }

        // частота мерцания в зависимости от режима
        if (dop_mode == 1) {
            period = 400;   // медленно
        }
        else if (dop_mode == 2) {
            period = 200;
        }
        else if (dop_mode == 3) {
            period = 100;
        }
        else if (dop_mode == 4) {
            period = 50;    // быстро
        }

        // мерцание
        blink_count++;
        if (blink_count >= period) {
            blink_count = 0;
            if (dop_state == 1) {
                dop_state = 0;
            }
            else {
                dop_state = 1;
            }
        }

        leds_off();
        if (dop_state == 1) {
            led_on(dop_led);
        }

        delay(1000);   // небольшая задержка чтобы мерцание было видно
    }
}
