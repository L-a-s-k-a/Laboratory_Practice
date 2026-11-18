#include "init.h"

static void delay_cycles(volatile uint32_t count) {
    while (count--) {
        __NOP();
    }
}

int main(void) {
    /* Для показа преподавателю вызываем версию на CMSIS */
    ___init_with_CMSIS();

    uint8_t mode = 0;
    uint8_t btn4_prev = 0;

    while (1) {
        /* Чтение кнопок через CMSIS */
        uint8_t btn1 = (GPIOC->IDR & GPIO_IDR_ID13) ? 1U : 0U;
        uint8_t btn2 = (GPIOE->IDR & GPIO_IDR_ID2)  ? 0U : 1U;
        uint8_t btn3 = (GPIOE->IDR & GPIO_IDR_ID4)  ? 0U : 1U;
        uint8_t btn4 = (GPIOE->IDR & GPIO_IDR_ID5)  ? 0U : 1U;

        /* Смена режима по нажатию 4-й кнопки */
        if (btn4 && !btn4_prev) {
            delay_cycles(50000);
            if (!(GPIOE->IDR & GPIO_IDR_ID5)) {
                mode = (mode + 1U) % 3U;
            }
        }
        btn4_prev = btn4;

        /* Сдвиг цветов по списку вниз */
        uint8_t green = 0, blue = 0, red = 0;
        if (mode == 0) {
            green = btn1; blue = btn2; red = btn3;
        } else if (mode == 1) {
            red = btn1; green = btn2; blue = btn3;
        } else {
            blue = btn1; red = btn2; green = btn3;
        }

        /* Запись в светодиоды через CMSIS */
        GPIOB->BSRR = green ? GPIO_BSRR_BS0  : GPIO_BSRR_BR0;
        GPIOB->BSRR = blue  ? GPIO_BSRR_BS7  : GPIO_BSRR_BR7;
        GPIOB->BSRR = red   ? GPIO_BSRR_BS14 : GPIO_BSRR_BR14;
    }
}
