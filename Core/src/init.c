#include "init.h"

// LED1 (PF13) - настройка прямым обращением к памяти
void GPIO_Init_Memory(void) {
    *(uint32_t *)(0x40023800UL + 0x30UL) |= 0x20UL;        // включение тактирования GPIOF
    *(uint32_t *)(0x40021400UL + 0x00UL) |= 0x4000000UL;   // PF13 на выход (MODER13 = 01)
    *(uint32_t *)(0x40021400UL + 0x04UL) |= 0x00UL;        // push-pull (OTYPER13 = 0)
    *(uint32_t *)(0x40021400UL + 0x08UL) |= 0x4000000UL;   // средняя скорость (OSPEEDR13 = 01)
    *(uint32_t *)(0x40021400UL + 0x18UL) |= 0x20000000UL;  // выключаем светодиод (BSRR, BR13)
}

// LED2 (PE9) - настройка через собственные макросы
void GPIO_Init_With_Myself_Macros(void) {
    BIT_SET(RCC_AHB1ENR, RCC_GPIOE_EN);           // тактирование GPIOE

    BIT_SET(GPIOE_MODER, GPIO_PIN_OUT_9);         // PE9 на выход
    BIT_CLEAR(GPIOE_OTYPER, GPIO_OFF_9);          // push-pull
    BIT_SET(GPIOE_OSPEEDR, GPIO_PIN_Med_9);       // средняя скорость
    BIT_SET(GPIOE_BSRR, GPIO_PIN_RESET_9);        // выключаем светодиод
}

// LED3-LED6 и кнопки - настройка через CMSIS
void GPIO_Init_CMSIS(void) {
    // тактирование портов D, E, F, G
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN | RCC_AHB1ENR_GPIOGEN);

    // светодиоды PE11, PE13 на выход
    SET_BIT(GPIOE->MODER, GPIO_MODER_MODER11_0 | GPIO_MODER_MODER13_0);
    SET_BIT(GPIOE->OSPEEDR, GPIO_OSPEEDER_OSPEEDR11_0 | GPIO_OSPEEDER_OSPEEDR13_0);

    // светодиоды PF14, PF15 на выход
    SET_BIT(GPIOF->MODER, GPIO_MODER_MODER14_0 | GPIO_MODER_MODER15_0);
    SET_BIT(GPIOF->OSPEEDR, GPIO_OSPEEDER_OSPEEDR14_0 | GPIO_OSPEEDER_OSPEEDR15_0);

    // выключаем светодиоды
    WRITE_REG(GPIOE->BSRR, GPIO_BSRR_BR11 | GPIO_BSRR_BR13);
    WRITE_REG(GPIOF->BSRR, GPIO_BSRR_BR14 | GPIO_BSRR_BR15);

    // кнопки PG2, PG3, PD2 на вход (MODER = 00)
    CLEAR_BIT(GPIOG->MODER, GPIO_MODER_MODER2 | GPIO_MODER_MODER3);
    CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODER2);

    // подтяжка к земле (pull-down, PUPDR = 10)
    SET_BIT(GPIOG->PUPDR, GPIO_PUPDR_PUPD2_1 | GPIO_PUPDR_PUPD3_1);
    SET_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPD2_1);
}

// общая инициализация для лабы
void GPIO_Init_CMSIS_LB1(void) {
    GPIO_Init_Memory();
    GPIO_Init_With_Myself_Macros();
    GPIO_Init_CMSIS();
}

// задержка пустым циклом
void delay(volatile uint32_t time) {
    while (time--) {
    }
}
