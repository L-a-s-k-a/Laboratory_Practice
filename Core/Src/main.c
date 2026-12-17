#include <stdint.h>

int main(void)
{
( uint32_t)(0x40023800UL + 0x30UL) |= 0x32UL; // Включение тактирования GPIOB, GPIOE, GPIOF (RCC_AHB1ENR)
/*Настройка GPIOE (PE9 зеленый - выход)*/
*(  uint32_t*)(0x40021000UL + 0x00UL) &= ~0xC0000UL;    // Сброс PE9
*(  uint32_t*)(0x40021000UL + 0x00UL) |=  0x40000UL;    // PE9 на выход
*(  uint32_t*)(0x40021000UL + 0x04UL) &= ~0x200UL;      // Push-pull PE9
*(  uint32_t*)(0x40021000UL + 0x08UL) &= ~0xC0000UL;    // Сброс скорости
*(  uint32_t*)(0x40021000UL + 0x08UL) |=  0x40000UL;    // Средняя скорость
*(  uint32_t*)(0x40021000UL + 0x0CUL) &= ~0xC0000UL;    // Без PU/PD

/*Проверка диодов перед работой*/
for (uint8_t t = 0; t < 3; t++)
{
    *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x4081UL;      // Вкл PB0, PB7, PB14
    *(  uint32_t*)(0x40021000UL + 0x18UL) = 0x200UL;       // Вкл PE9
    *(  uint32_t*)(0x40021400UL + 0x18UL) = 0x9000UL;      // Вкл PF12, PF15
    for (  uint32_t i = 0; i < 500000UL; i++);             // Задержка

    *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x40810000UL;  // Выкл PB0, PB7, PB14
    *(  uint32_t*)(0x40021000UL + 0x18UL) = 0x02000000UL;  // Выкл PE9
    *(  uint32_t*)(0x40021400UL + 0x18UL) = 0x90000000UL;  // Выкл PF12, PF15
    for (  uint32_t i = 0; i < 500000UL; i++);             // Задержка
}

/*Режим 0: все внешние диоды горят постоянно*/
*(  uint32_t*)(0x40021000UL + 0x18UL) = 0x200UL;           // Вкл PE9
*(  uint32_t*)(0x40021400UL + 0x18UL) = 0x9000UL;          // Вкл PF12, PF15

uint8_t count = 0;
while (1)
{
    switch (count)
    {
        case 0: // Все порты - выходы, диоды горят
            // Кнопка PF13 -> Смена режима
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x2000UL) != 0) {
                for (  uint32_t i = 0; i < 1000000UL; i++){} // Антидребез

                // PE9 -> вход с pull-up
                *(  uint32_t*)(0x40021000UL + 0x00UL) &= ~0xC0000UL;
                *(  uint32_t*)(0x40021000UL + 0x0CUL) &= ~0xC0000UL;
                *(  uint32_t*)(0x40021000UL + 0x0CUL) |=  0x40000UL;
                count = 1;
            }
            break;

        case 1: // PE9 - вход
            // Кнопка PE9 -> Зеленый PB0
            if ((*(  uint32_t*)(0x40021000UL + 0x10UL) & 0x200UL) == 0) {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x1UL;        // Вкл PB0
            } else {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x10000UL;    // Выкл PB0
            }

            // Кнопка PF13 -> Смена режима
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x2000UL) != 0) {
                for (  uint32_t i = 0; i < 1000000UL; i++){}

                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x10000UL;    // Выкл PB0
                // PE9 -> снова выход, диод горит
                *(  uint32_t*)(0x40021000UL + 0x18UL) = 0x200UL;
                *(  uint32_t*)(0x40021000UL + 0x0CUL) &= ~0xC0000UL;
                *(  uint32_t*)(0x40021000UL + 0x00UL) |=  0x40000UL;
                // PF12 -> вход с pull-up
                *(  uint32_t*)(0x40021400UL + 0x00UL) &= ~0x3000000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) &= ~0x3000000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) |=  0x1000000UL;
                count = 2;
            }
            break;

        case 2: // PF12 - вход
            // Кнопка PF12 -> Синий PB7
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x1000UL) == 0) {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x80UL;       // Вкл PB7
            } else {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x800000UL;   // Выкл PB7
            }

            // Кнопка PF13 -> Смена режима
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x2000UL) != 0) {
                for (  uint32_t i = 0; i < 1000000UL; i++){}

                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x800000UL;   // Выкл PB7
                // PF12 -> снова выход, диод горит
                *(  uint32_t*)(0x40021400UL + 0x18UL) = 0x1000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) &= ~0x3000000UL;
                *(  uint32_t*)(0x40021400UL + 0x00UL) |=  0x1000000UL;
                // PF15 -> вход с pull-up
                *(  uint32_t*)(0x40021400UL + 0x00UL) &= ~0xC0000000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) &= ~0xC0000000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) |=  0x40000000UL;
                count = 3;
            }
            break;

        case 3: // PF15 - вход
            // Кнопка PF15 -> Красный PB14
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x8000UL) == 0) {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x4000UL;     // Вкл PB14
            } else {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x40000000UL; // Выкл PB14
            }

            // Кнопка PF13 -> Смена режима
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x2000UL) != 0) {
                for (  uint32_t i = 0; i < 1000000UL; i++){};

                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x40000000UL; // Выкл PB14
                // Все порты -> вход с pull-up (PE9, PF12, PF15)
                *(  uint32_t*)(0x40021000UL + 0x00UL) &= ~0xC0000UL;
                *(  uint32_t*)(0x40021000UL + 0x0CUL) &= ~0xC0000UL;
                *(  uint32_t*)(0x40021000UL + 0x0CUL) |=  0x40000UL;
                *(  uint32_t*)(0x40021400UL + 0x00UL) &= ~0xC3000000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) &= ~0xC3000000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) |=  0x41000000UL;
                count = 4;
            }
            break;

        case 4: // Все порты - входы
            // Кнопка PE9 -> Зеленый PB0
            if ((*(  uint32_t*)(0x40021000UL + 0x10UL) & 0x200UL) == 0) {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x1UL;
            } else {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x10000UL;
            }
            // Кнопка PF12 -> Синий PB7
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x1000UL) == 0) {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x80UL;
            } else {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x800000UL;
            }
            // Кнопка PF15 -> Красный PB14
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x8000UL) == 0) {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x4000UL;
            } else {
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x40000000UL;
            }

            // Кнопка PF13 -> Смена режима (возврат в режим 0)
            if ((*(  uint32_t*)(0x40021400UL + 0x10UL) & 0x2000UL) != 0) {
                for (  uint32_t i = 0; i < 1000000UL; i++){}
                *(  uint32_t*)(0x40020400UL + 0x18UL) = 0x40810000UL; // Выкл PB0, PB7, PB14
                // Все порты -> выход, диоды горят
                *(  uint32_t*)(0x40021000UL + 0x18UL) = 0x200UL;      // PE9 = 1
                *(  uint32_t*)(0x40021400UL + 0x18UL) = 0x9000UL;     // PF12, PF15 = 1
                *(  uint32_t*)(0x40021000UL + 0x0CUL) &= ~0xC0000UL;
                *(  uint32_t*)(0x40021000UL + 0x00UL) |=  0x40000UL;
                *(  uint32_t*)(0x40021400UL + 0x0CUL) &= ~0xC3000000UL;
                *(  uint32_t*)(0x40021400UL + 0x00UL) |=  0x41000000UL;
                count = 0;
            }
            break;

        default:
            count = 0;
            break;
    } // Конец switch
}
}
/*#include <stdint.h>

#define REG(addr)            (*(volatile uint32_t *)(addr))

#define RCC_BASE             0x40023800UL
#define GPIOB_BASE           0x40020400UL
#define GPIOE_BASE           0x40021000UL
#define GPIOF_BASE           0x40021400UL


#define RCC_AHB1ENR          REG(RCC_BASE + 0x30UL)

#define GPIO_MODER(port)     REG((port) + 0x00UL)
#define GPIO_OTYPER(port)    REG((port) + 0x04UL)
#define GPIO_OSPEEDR(port)   REG((port) + 0x08UL)
#define GPIO_PUPDR(port)     REG((port) + 0x0CUL)
#define GPIO_IDR(port)       REG((port) + 0x10UL)
#define GPIO_BSRR(port)      REG((port) + 0x18UL)


#define RCC_GPIOBEN          (1UL << 1)
#define RCC_GPIOEEN          (1UL << 4)
#define RCC_GPIOFEN          (1UL << 5)


#define FIELD2_MASK(pin)     (3UL << ((pin) * 2U))   
#define FIELD2_01(pin)       (1UL << ((pin) * 2U))   
#define FIELD2_10(pin)       (2UL << ((pin) * 2U))   

#define MODE_OUTPUT(pin)     FIELD2_01(pin)
#define SPEED_MEDIUM(pin)    FIELD2_01(pin)
#define PULL_UP(pin)         FIELD2_01(pin)
#define PULL_DOWN(pin)       FIELD2_10(pin)

#define PIN_SET(port, pin)    (GPIO_BSRR(port) = (1UL << (pin)))
#define PIN_RESET(port, pin)  (GPIO_BSRR(port) = (1UL << ((pin) + 16U)))
#define PIN_READ(port, pin)   ((GPIO_IDR(port) >> (pin)) & 1UL)


#define PIN_AS_OUTPUT(port, pin)  do {                                        \
        GPIO_OTYPER(port)  &= ~(1UL << (pin));                                \
        GPIO_OSPEEDR(port)  = (GPIO_OSPEEDR(port) & ~FIELD2_MASK(pin))        \
                              | SPEED_MEDIUM(pin);                            \
        GPIO_PUPDR(port)   &= ~FIELD2_MASK(pin);                              \
        GPIO_MODER(port)    = (GPIO_MODER(port) & ~FIELD2_MASK(pin))          \
                              | MODE_OUTPUT(pin);                             \
    } while (0)


#define PIN_AS_INPUT_PU(port, pin) do {                                       \
        GPIO_MODER(port) &= ~FIELD2_MASK(pin);                                \
        GPIO_PUPDR(port)  = (GPIO_PUPDR(port) & ~FIELD2_MASK(pin))            \
                            | PULL_UP(pin);                                   \
    } while (0)


#define LED_PORT             GPIOB_BASE
#define LED_GREEN            0U     
#define LED_BLUE             7U     
#define LED_RED              14U    


#define EXT1_PORT            GPIOE_BASE
#define EXT1_PIN             9U     
#define EXT2_PORT            GPIOF_BASE
#define EXT2_PIN             12U    
#define EXT3_PORT            GPIOF_BASE
#define EXT3_PIN             15U    


#define BTN_PORT             GPIOF_BASE
#define BTN_PIN              13U    


#define DELAY_BLINK          500000UL
#define DELAY_DEBOUNCE       1000000UL
#define DELAY(n)             for (volatile uint32_t _i = 0; _i < (n); _i++) {}


#define EXT_PRESSED(port, pin)   (PIN_READ(port, pin) == 0U)

#define BTN_PRESSED()            (PIN_READ(BTN_PORT, BTN_PIN) != 0U)


#define MIRROR(btn_port, btn_pin, led) do {                                   \
        if (EXT_PRESSED(btn_port, btn_pin)) PIN_SET(LED_PORT, led);           \
        else                                PIN_RESET(LED_PORT, led);         \
    } while (0)


static uint8_t mode_button_clicked(void)
{
    if (BTN_PRESSED()) {
        DELAY(DELAY_DEBOUNCE);
        while (BTN_PRESSED()) {}
        DELAY(DELAY_DEBOUNCE / 4U);
        return 1U;
    }
    return 0U;
}

int main(void)
{
    
    RCC_AHB1ENR |= RCC_GPIOBEN | RCC_GPIOEEN | RCC_GPIOFEN;
    (void)RCC_AHB1ENR;  

    
    PIN_AS_OUTPUT(LED_PORT, LED_GREEN);
    PIN_AS_OUTPUT(LED_PORT, LED_BLUE);
    PIN_AS_OUTPUT(LED_PORT, LED_RED);

    
    PIN_AS_OUTPUT(EXT1_PORT, EXT1_PIN);
    PIN_AS_OUTPUT(EXT2_PORT, EXT2_PIN);
    PIN_AS_OUTPUT(EXT3_PORT, EXT3_PIN);

    
    GPIO_MODER(BTN_PORT) &= ~FIELD2_MASK(BTN_PIN);
    GPIO_PUPDR(BTN_PORT) &= ~FIELD2_MASK(BTN_PIN);
    
   
    for (uint8_t t = 0; t < 3U; t++) {
        PIN_SET(LED_PORT, LED_GREEN); PIN_SET(LED_PORT, LED_BLUE); PIN_SET(LED_PORT, LED_RED);
        PIN_SET(EXT1_PORT, EXT1_PIN); PIN_SET(EXT2_PORT, EXT2_PIN); PIN_SET(EXT3_PORT, EXT3_PIN);
        DELAY(DELAY_BLINK);

        PIN_RESET(LED_PORT, LED_GREEN); PIN_RESET(LED_PORT, LED_BLUE); PIN_RESET(LED_PORT, LED_RED);
        PIN_RESET(EXT1_PORT, EXT1_PIN); PIN_RESET(EXT2_PORT, EXT2_PIN); PIN_RESET(EXT3_PORT, EXT3_PIN);
        DELAY(DELAY_BLINK);
    }

    
    PIN_SET(EXT1_PORT, EXT1_PIN);
    PIN_SET(EXT2_PORT, EXT2_PIN);
    PIN_SET(EXT3_PORT, EXT3_PIN);

    uint8_t mode = 0;

    while (1)
    {
        switch (mode)
        {
        case 0: // Все внешние линии - выходы, диоды горят 
            if (mode_button_clicked()) {
                PIN_AS_INPUT_PU(EXT1_PORT, EXT1_PIN);
                mode = 1;
            }
            break;

        case 1: // PE9 - вход 
            MIRROR(EXT1_PORT, EXT1_PIN, LED_GREEN);

            if (mode_button_clicked()) {
                PIN_RESET(LED_PORT, LED_GREEN);
                PIN_SET(EXT1_PORT, EXT1_PIN);          //сначала уровень 
                PIN_AS_OUTPUT(EXT1_PORT, EXT1_PIN);    /// потом режим    
                PIN_AS_INPUT_PU(EXT2_PORT, EXT2_PIN);
                mode = 2;
            }
            break;

        case 2: // PF12 - вход 
            MIRROR(EXT2_PORT, EXT2_PIN, LED_BLUE);
            if (mode_button_clicked()) {
                PIN_RESET(LED_PORT, LED_BLUE);
                PIN_SET(EXT2_PORT, EXT2_PIN);
                PIN_AS_OUTPUT(EXT2_PORT, EXT2_PIN);
                PIN_AS_INPUT_PU(EXT3_PORT, EXT3_PIN);
                mode = 3;
            }
            break;

        case 3: // PF15 - вход 
            MIRROR(EXT3_PORT, EXT3_PIN, LED_RED);

            if (mode_button_clicked()) {
                PIN_RESET(LED_PORT, LED_RED);
                PIN_AS_INPUT_PU(EXT1_PORT, EXT1_PIN);
                PIN_AS_INPUT_PU(EXT2_PORT, EXT2_PIN);
                PIN_AS_INPUT_PU(EXT3_PORT, EXT3_PIN);
                mode = 4;
            }
            break;

        case 4: // Все внешние линии - входы 
            MIRROR(EXT1_PORT, EXT1_PIN, LED_GREEN);
            MIRROR(EXT2_PORT, EXT2_PIN, LED_BLUE);
            MIRROR(EXT3_PORT, EXT3_PIN, LED_RED);

            if (mode_button_clicked()) {
                PIN_RESET(LED_PORT, LED_GREEN);
                PIN_RESET(LED_PORT, LED_BLUE);
                PIN_RESET(LED_PORT, LED_RED);

                PIN_SET(EXT1_PORT, EXT1_PIN);
                PIN_SET(EXT2_PORT, EXT2_PIN);
                PIN_SET(EXT3_PORT, EXT3_PIN);
                PIN_AS_OUTPUT(EXT1_PORT, EXT1_PIN);
                PIN_AS_OUTPUT(EXT2_PORT, EXT2_PIN);
                PIN_AS_OUTPUT(EXT3_PORT, EXT3_PIN);
                mode = 0;
            }
            break;

        default:
            mode = 0;
            break;
        }
    }
}
*/
/* 
#include "stm32f4xx.h"

//Задержки
#define DELAY_BLINK      500000UL
#define DELAY_DEBOUNCE   1000000UL

static void delay(volatile uint32_t n)
{
    while (n--) { __NOP(); }
}

// Светодиоды платы (GPIOB)
#define LED_GREEN_ON()    (GPIOB->BSRR = GPIO_BSRR_BS0)    //LD1 PB0 
#define LED_GREEN_OFF()   (GPIOB->BSRR = GPIO_BSRR_BR0)
#define LED_BLUE_ON()     (GPIOB->BSRR = GPIO_BSRR_BS7)    // LD2 PB7  
#define LED_BLUE_OFF()    (GPIOB->BSRR = GPIO_BSRR_BR7)
#define LED_RED_ON()      (GPIOB->BSRR = GPIO_BSRR_BS14)   // LD3 PB14 
#define LED_RED_OFF()     (GPIOB->BSRR = GPIO_BSRR_BR14)
#define LEDS_ALL_ON()     (GPIOB->BSRR = GPIO_BSRR_BS0 | GPIO_BSRR_BS7 | GPIO_BSRR_BS14)
#define LEDS_ALL_OFF()    (GPIOB->BSRR = GPIO_BSRR_BR0 | GPIO_BSRR_BR7 | GPIO_BSRR_BR14)

#define PE9_HIGH()        (GPIOE->BSRR = GPIO_BSRR_BS9)
#define PE9_LOW()         (GPIOE->BSRR = GPIO_BSRR_BR9)
#define PF12_15_HIGH()    (GPIOF->BSRR = GPIO_BSRR_BS12 | GPIO_BSRR_BS15)
#define PF12_15_LOW()     (GPIOF->BSRR = GPIO_BSRR_BR12 | GPIO_BSRR_BR15)

// Кнопки на внешних линиях: нажата = 0 (замыкает на GND) 
#define PE9_PRESSED()     ((GPIOE->IDR & GPIO_IDR_ID9)  == 0U)
#define PF12_PRESSED()    ((GPIOF->IDR & GPIO_IDR_ID12) == 0U)
#define PF15_PRESSED()    ((GPIOF->IDR & GPIO_IDR_ID15) == 0U)

// Кнопка режима PF13: нажата = 1
#define BTN_PRESSED()     ((GPIOF->IDR & GPIO_IDR_ID13) != 0U)

// Переключение направлений
static void PE9_output(void)
{
    GPIOE->PUPDR &= ~GPIO_PUPDR_PUPD9;
    GPIOE->MODER  = (GPIOE->MODER & ~GPIO_MODER_MODER9) | GPIO_MODER_MODER9_0;
}
static void PE9_input_pu(void)
{
    GPIOE->MODER &= ~GPIO_MODER_MODER9;
    GPIOE->PUPDR  = (GPIOE->PUPDR & ~GPIO_PUPDR_PUPD9) | GPIO_PUPDR_PUPD9_0;
}

static void PF12_output(void)
{
    GPIOF->PUPDR &= ~GPIO_PUPDR_PUPD12;
    GPIOF->MODER  = (GPIOF->MODER & ~GPIO_MODER_MODER12) | GPIO_MODER_MODER12_0;
}
static void PF12_input_pu(void)
{
    GPIOF->MODER &= ~GPIO_MODER_MODER12;
    GPIOF->PUPDR  = (GPIOF->PUPDR & ~GPIO_PUPDR_PUPD12) | GPIO_PUPDR_PUPD12_0;
}

static void PF15_output(void)
{
    GPIOF->PUPDR &= ~GPIO_PUPDR_PUPD15;
    GPIOF->MODER  = (GPIOF->MODER & ~GPIO_MODER_MODER15) | GPIO_MODER_MODER15_0;
}
static void PF15_input_pu(void)
{
    GPIOF->MODER &= ~GPIO_MODER_MODER15;
    GPIOF->PUPDR  = (GPIOF->PUPDR & ~GPIO_PUPDR_PUPD15) | GPIO_PUPDR_PUPD15_0;
}

// Кнопка режима: антидребезг + ожидание отпускания 
static uint8_t mode_button_clicked(void)
{
    if (BTN_PRESSED()) {
        delay(DELAY_DEBOUNCE);
        while (BTN_PRESSED()) {}
        delay(DELAY_DEBOUNCE / 4U);
        return 1U;
    }
    return 0U;
}

static void gpio_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN;
    (void)RCC->AHB1ENR;

    // PB0, PB7, PB14 - выходы push-pull (светодиоды платы) 
    GPIOB->MODER   = (GPIOB->MODER & ~(GPIO_MODER_MODER0 | GPIO_MODER_MODER7 | GPIO_MODER_MODER14))
                   | (GPIO_MODER_MODER0_0 | GPIO_MODER_MODER7_0 | GPIO_MODER_MODER14_0);
    GPIOB->OTYPER &= ~(GPIO_OTYPER_OT0 | GPIO_OTYPER_OT7 | GPIO_OTYPER_OT14);
    GPIOB->PUPDR  &= ~(GPIO_PUPDR_PUPD0 | GPIO_PUPDR_PUPD7 | GPIO_PUPDR_PUPD14);

    // PE9 - выход push-pull, средняя скорость 
    GPIOE->OTYPER  &= ~GPIO_OTYPER_OT9;
    GPIOE->OSPEEDR  = (GPIOE->OSPEEDR & ~GPIO_OSPEEDR_OSPEED9) | GPIO_OSPEEDR_OSPEED9_0;
    PE9_output();

    // PF12, PF15 - выходы push-pull, средняя скорость 
    GPIOF->OTYPER  &= ~(GPIO_OTYPER_OT12 | GPIO_OTYPER_OT15);
    GPIOF->OSPEEDR  = (GPIOF->OSPEEDR & ~(GPIO_OSPEEDR_OSPEED12 | GPIO_OSPEEDR_OSPEED15))
                    | (GPIO_OSPEEDR_OSPEED12_0 | GPIO_OSPEEDR_OSPEED15_0);
    PF12_output();
    PF15_output();

    // PF13 - вход (кнопка режима) 
    GPIOF->MODER &= ~GPIO_MODER_MODER13;
    GPIOF->PUPDR &= ~GPIO_PUPDR_PUPD13;
    // Если нет внешнего резистора к GND, раскомментируйте: 
    // GPIOF->PUPDR |= GPIO_PUPDR_PUPD13_1; 
}

int main(void)
{
    gpio_init();

    // Проверка диодов 
    for (uint8_t t = 0; t < 3U; t++) {
        LEDS_ALL_ON();  PE9_HIGH(); PF12_15_HIGH();
        delay(DELAY_BLINK);
        LEDS_ALL_OFF(); PE9_LOW();  PF12_15_LOW();
        delay(DELAY_BLINK);
    }

    // Режим 0: все внешние диоды горят 
    PE9_HIGH();
    PF12_15_HIGH();

    uint8_t mode = 0;

    while (1)
    {
        switch (mode)
        {
        case 0: // Все внешние линии - выходы 
            if (mode_button_clicked()) {
                PE9_input_pu();
                mode = 1;
            }
            break;

        case 1: // PE9 - вход -> зелёный 
            if (PE9_PRESSED()) LED_GREEN_ON(); else LED_GREEN_OFF();

            if (mode_button_clicked()) {
                LED_GREEN_OFF();
                PE9_HIGH();
                PE9_output();
                PF12_input_pu();
                mode = 2;
            }
            break;

        case 2: // PF12 - вход -> синий 
            if (PF12_PRESSED()) LED_BLUE_ON(); else LED_BLUE_OFF();

            if (mode_button_clicked()) {
                LED_BLUE_OFF();
                GPIOF->BSRR = GPIO_BSRR_BS12;
                PF12_output();
                PF15_input_pu();
                mode = 3;
            }
            break;

        case 3: // PF15 - вход -> красный 
            if (PF15_PRESSED()) LED_RED_ON(); else LED_RED_OFF();

            if (mode_button_clicked()) {
                LED_RED_OFF();
                PE9_input_pu();
                PF12_input_pu();
                PF15_input_pu();
                mode = 4;
            }
            break;

        case 4: // Все внешние линии - входы 
            if (PE9_PRESSED())  LED_GREEN_ON(); else LED_GREEN_OFF();
            if (PF12_PRESSED()) LED_BLUE_ON();  else LED_BLUE_OFF();
            if (PF15_PRESSED()) LED_RED_ON();   else LED_RED_OFF();

            if (mode_button_clicked()) {
                LEDS_ALL_OFF();
                PE9_HIGH();
                PF12_15_HIGH();
                PE9_output();
                PF12_output();
                PF15_output();
                mode = 0;
            }
            break;

        default:
            mode = 0;
            break;
        }
    }
}
*/