#include "init.h"

/* ТИП 1. ПРЯМОЕ ОБРАЩЕНИЕ К ПАМЯТИ*/
void ___init_with_mem(void) {
    *(uint32_t*)(0x40023800UL + 0x30UL) |= 0x16; //GPIOB

    *(uint32_t*)(0x40020400UL + 0x00UL) &= ~0x3000C003; //пины PB0, PB7 и PB14 (регистр GPIOB_MODER)
    *(uint32_t*)(0x40020400UL + 0x00UL) |= 0x10004001; //Output mode для пинов

    *(uint32_t*)(0x40020800UL + 0x00UL) &= ~0x0C000000; //Input mode для  PC13

    *(uint32_t*)(0x40021000UL + 0x00UL) &= ~0x00000F30; //PE2, PE4 и PE5 Input mode

    *(uint32_t*)(0x40021000UL + 0x0CUL) &= ~0x00000F30; //регистр GPIOE_PUPDR
    *(uint32_t*)(0x40021000UL + 0x0CUL) |= 0x00000510; //Pull-Up
}

void ___run_with_mem(void) {
    int mode = 0;
    int b4_prev = 0;

    while (1) {
        int b1 = (*(uint32_t*)(0x40020800UL + 0x10UL) & 0x00002000) ? 1 : 0;
        int b2 = (*(uint32_t*)(0x40021000UL + 0x10UL) & 0x00000004) ? 0 : 1;
        int b3 = (*(uint32_t*)(0x40021000UL + 0x10UL) & 0x00000010) ? 0 : 1;
        int b4 = (*(uint32_t*)(0x40021000UL + 0x10UL) & 0x00000020) ? 0 : 1;

        if (b4 == 1 && b4_prev == 0) {
            for (int d = 0; d < 50000; d++) { __asm__("nop"); }
            if (((*(uint32_t*)(0x40021000UL + 0x10UL) & 0x00000020) ? 0 : 1) == 1) {
                mode = (mode + 1) % 3;
            }
        }
        b4_prev = b4;

        int green = 0, blue = 0, red = 0;
        if (mode == 0) { green = b1; blue = b2; red = b3; }
        else if (mode == 1) { red = b1; green = b2; blue = b3; }
        else { blue = b1; red = b2; green = b3; }

        *(uint32_t*)(0x40020400UL + 0x18UL) = green ? 0x00000001 : 0x00010000;
        *(uint32_t*)(0x40020400UL + 0x18UL) = blue ? 0x00000080 : 0x00800000;
        *(uint32_t*)(0x40020400UL + 0x18UL) = red ? 0x00004000 : 0x40000000;
    }
}

/* ТИП 2.С ИСПОЛЬЗОВАНИЕМ МАКРОСОВ*/
void ___init_with_macro(void) {
    BIT_SET(MY_RCC_AHB1ENR, RCC_GPIOB | RCC_GPIOC | RCC_GPIOE);

    BIT_CLEAR(MY_GPIOB_MODER, (3UL << 0) | (3UL << 14) | (3UL << 28));
    BIT_SET(MY_GPIOB_MODER,   (1UL << 0) | (1UL << 14) | (1UL << 28));

    BIT_CLEAR(MY_GPIOC_MODER, (3UL << 26));

    BIT_CLEAR(MY_GPIOE_MODER, (3UL << 4) | (3UL << 8) | (3UL << 10));
    BIT_CLEAR(MY_GPIOE_PUPDR, (3UL << 4) | (3UL << 8) | (3UL << 10));
    BIT_SET(MY_GPIOE_PUPDR,   (1UL << 4) | (1UL << 8) | (1UL << 10));
}

void ___run_with_macro(void) {
    int mode = 0;
    int b4_prev = 0;

    while (1) {
        int b1 = BIT_READ(MY_GPIOC_IDR, BTN1_MASK) ? 1 : 0;
        int b2 = BIT_READ(MY_GPIOE_IDR, BTN2_MASK) ? 0 : 1;
        int b3 = BIT_READ(MY_GPIOE_IDR, BTN3_MASK) ? 0 : 1;
        int b4 = BIT_READ(MY_GPIOE_IDR, BTN4_MASK) ? 0 : 1;

        if (b4 == 1 && b4_prev == 0) {
            for (int d = 0; d < 50000; d++) { __asm__("nop"); }
            if (!BIT_READ(MY_GPIOE_IDR, BTN4_MASK)) {
                mode = (mode + 1) % 3;
            }
        }
        b4_prev = b4;

        int green = 0, blue = 0, red = 0;
        if (mode == 0) { green = b1; blue = b2; red = b3; }
        else if (mode == 1) { red = b1; green = b2; blue = b3; }
        else { blue = b1; red = b2; green = b3; }

        MY_GPIOB_BSRR = green ? LED_GREEN_ON : LED_GREEN_OFF;
        MY_GPIOB_BSRR = blue  ? LED_BLUE_ON  : LED_BLUE_OFF;
        MY_GPIOB_BSRR = red   ? LED_RED_ON   : LED_RED_OFF;
    }
}

/* ТИП 3. С ИСПОЛЬЗОВАНИЕМ CMSIS*/
void ___init_with_CMSIS(void) {
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOEEN;

    GPIOB->MODER &= ~(GPIO_MODER_MODER0 | GPIO_MODER_MODER7 | GPIO_MODER_MODER14);
    GPIOB->MODER |=  (GPIO_MODER_MODER0_0 | GPIO_MODER_MODER7_0 | GPIO_MODER_MODER14_0);

    GPIOC->MODER &= ~GPIO_MODER_MODER13;

    GPIOE->MODER &= ~(GPIO_MODER_MODER2 | GPIO_MODER_MODER4 | GPIO_MODER_MODER5);
    GPIOE->PUPDR &= ~(GPIO_PUPDR_PUPD2 | GPIO_PUPDR_PUPD4 | GPIO_PUPDR_PUPD5);
    GPIOE->PUPDR |=  (GPIO_PUPDR_PUPD2_0 | GPIO_PUPDR_PUPD4_0 | GPIO_PUPDR_PUPD5_0);
}

void ___run_with_CMSIS(void) {
    int mode = 0;
    int b4_prev = 0;

    while (1) {
        int b1 = (GPIOC->IDR & GPIO_IDR_ID13) ? 1 : 0;
        int b2 = (GPIOE->IDR & GPIO_IDR_ID2)  ? 0 : 1;
        int b3 = (GPIOE->IDR & GPIO_IDR_ID4)  ? 0 : 1;
        int b4 = (GPIOE->IDR & GPIO_IDR_ID5)  ? 0 : 1;

        if (b4 == 1 && b4_prev == 0) {
            for (int d = 0; d < 50000; d++) { __NOP(); }
            if (!(GPIOE->IDR & GPIO_IDR_ID5)) {
                mode = (mode + 1) % 3;
            }
        }
        b4_prev = b4;

        int green = 0, blue = 0, red = 0;
        if (mode == 0) { green = b1; blue = b2; red = b3; }
        else if (mode == 1) { red = b1; green = b2; blue = b3; }
        else { blue = b1; red = b2; green = b3; }

        GPIOB->BSRR = green ? GPIO_BSRR_BS0  : GPIO_BSRR_BR0;
        GPIOB->BSRR = blue  ? GPIO_BSRR_BS7  : GPIO_BSRR_BR7;
        GPIOB->BSRR = red   ? GPIO_BSRR_BS14 : GPIO_BSRR_BR14;
    }
}

/* ДОП ЗАДАНИЕ*/
void ___run_dop_task(void) {
    int count = 0;
    int bright = 500;
    int max_bright = 500;
    int b1_prev = 0, b2_prev = 0, b3_prev = 0, b4_prev = 0;

    while (1) {
        int b1 = (GPIOC->IDR & (1 << 13)) ? 1 : 0;
        int b2 = (GPIOE->IDR & (1 << 2))  ? 0 : 1;
        int b3 = (GPIOE->IDR & (1 << 4))  ? 0 : 1;
        int b4 = (GPIOE->IDR & (1 << 5))  ? 0 : 1;

        if (b1 == 1 && b1_prev == 0) {
            if (count < 3) count++;
            for (int d = 0; d < 50000; d++) { __NOP(); }
        }
        if (b2 == 1 && b2_prev == 0) {
            if (count > 0) count--;
            for (int d = 0; d < 50000; d++) { __NOP(); }
        }
        if (b3 == 1 && b3_prev == 0) {
            if (bright + 200 <= max_bright) {
                bright += 200;
            } else {
                bright = max_bright;
            }
            for (int d = 0; d < 50000; d++) { __NOP(); }
        }
        if (b4 == 1 && b4_prev == 0) {
            if (bright - 200 >= 100) {
                bright -= 200;
            } else {
                bright = 100;
            }
            for (int d = 0; d < 50000; d++) { __NOP(); }
        }

        b1_prev = b1;
        b2_prev = b2;
        b3_prev = b3;
        b4_prev = b4;

        if (count >= 1) GPIOB->BSRR = (1 << 0);
        if (count >= 2) GPIOB->BSRR = (1 << 7);
        if (count >= 3) GPIOB->BSRR = (1 << 14);

        for (int i = 0; i < bright; i++) { __NOP(); }

        GPIOB->BSRR = (1 << 16) | (1 << 23) | (1 << 30);

        for (int i = 0; i < (max_bright - bright); i++) { __NOP(); }
    }
}
