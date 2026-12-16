#include "stm32f4xx.h"
#include <stdint.h>

/* Режимы каналов: 0 - вход, 1 - выход */
#define MODE_INPUT          0U
#define MODE_OUTPUT         1U

static uint8_t ch1_mode = MODE_INPUT;
static uint8_t ch2_mode = MODE_INPUT;
static uint8_t ch3_mode = MODE_INPUT;
static uint8_t press_step = 0U;

static void delay_cycles(volatile uint32_t count)
{
    while (count > 0U) {
        count--;
    }
}

static void set_ch1_mode(uint8_t mode)
{
    ch1_mode = mode;
    SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR0);

    CLEAR_BIT(GPIOE->MODER, GPIO_MODER_MODER2);
    CLEAR_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR2);

    if (mode == MODE_OUTPUT) {
        SET_BIT(GPIOE->MODER, GPIO_MODER_MODER2_0);
        CLEAR_BIT(GPIOE->OTYPER, GPIO_OTYPER_OT2);
        CLEAR_BIT(GPIOE->OSPEEDR, GPIO_OSPEEDR_OSPEED2);
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS2);
    } else {
        SET_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR2_0);
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR2);
    }
}

static void set_ch2_mode(uint8_t mode)
{
    ch2_mode = mode;
    SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR7);

    CLEAR_BIT(GPIOE->MODER, GPIO_MODER_MODER3);
    CLEAR_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR3);

    if (mode == MODE_OUTPUT) {
        SET_BIT(GPIOE->MODER, GPIO_MODER_MODER3_0);
        CLEAR_BIT(GPIOE->OTYPER, GPIO_OTYPER_OT3);
        CLEAR_BIT(GPIOE->OSPEEDR, GPIO_OSPEEDR_OSPEED3);
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS3);
    } else {
        SET_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR3_0);
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR3);
    }
}

static void set_ch3_mode(uint8_t mode)
{
    ch3_mode = mode;
    SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR14);

    CLEAR_BIT(GPIOE->MODER, GPIO_MODER_MODER4);
    CLEAR_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR4);

    if (mode == MODE_OUTPUT) {
        SET_BIT(GPIOE->MODER, GPIO_MODER_MODER4_0);
        CLEAR_BIT(GPIOE->OTYPER, GPIO_OTYPER_OT4);
        CLEAR_BIT(GPIOE->OSPEEDR, GPIO_OSPEEDR_OSPEED4);
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS4);
    } else {
        SET_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR4_0);
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR4);
    }
}

static void hardware_init(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOEEN);

    /* Кнопка BTN4 (PE5) на вход с pull-up */
    CLEAR_BIT(GPIOE->MODER, GPIO_MODER_MODER5);
    CLEAR_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR5);
    SET_BIT(GPIOE->PUPDR, GPIO_PUPDR_PUPDR5_0);

    /* Встроенные светодиоды PB0, PB7, PB14 на выход push-pull */
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODER0);
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODER0_0);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT0);
    SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR0);

    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODER7);
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODER7_0);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT7);
    SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR7);

    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODER14);
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODER14_0);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT14);
    SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR14);

    set_ch1_mode(MODE_INPUT);
    set_ch2_mode(MODE_INPUT);
    set_ch3_mode(MODE_INPUT);
}

static void apply_step(uint8_t step)
{
    switch (step) {
        case 1U:
            set_ch1_mode(MODE_OUTPUT);
            set_ch2_mode(MODE_INPUT);
            set_ch3_mode(MODE_INPUT);
            break;
        case 2U:
            set_ch1_mode(MODE_INPUT);
            set_ch2_mode(MODE_OUTPUT);
            set_ch3_mode(MODE_INPUT);
            break;
        case 3U:
            set_ch1_mode(MODE_INPUT);
            set_ch2_mode(MODE_INPUT);
            set_ch3_mode(MODE_OUTPUT);
            break;
        case 4U:
            set_ch1_mode(MODE_INPUT);
            set_ch2_mode(MODE_INPUT);
            set_ch3_mode(MODE_INPUT);
            break;
        case 5U:
            set_ch1_mode(MODE_OUTPUT);
            set_ch2_mode(MODE_OUTPUT);
            set_ch3_mode(MODE_OUTPUT);
            break;
        default:
            break;
    }
}

static void update_channels(void)
{
    if (ch1_mode == MODE_OUTPUT) {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS2);
        SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS0);
    } else {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR2);
        if (READ_BIT(GPIOE->IDR, GPIO_IDR_ID2) == 0U) {
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS0);
        } else {
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR0);
        }
    }

    if (ch2_mode == MODE_OUTPUT) {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS3);
        SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS7);
    } else {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR3);
        if (READ_BIT(GPIOE->IDR, GPIO_IDR_ID3) == 0U) {
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS7);
        } else {
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR7);
        }
    }

    if (ch3_mode == MODE_OUTPUT) {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BS4);
        SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS14);
    } else {
        SET_BIT(GPIOE->BSRR, GPIO_BSRR_BR4);
        if (READ_BIT(GPIOE->IDR, GPIO_IDR_ID4) == 0U) {
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS14);
        } else {
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR14);
        }
    }
}

int main(void)
{
    uint8_t prev_btn4 = 0U;
    uint8_t now_btn4 = 0U;

    hardware_init();

    while (1) {
        if (READ_BIT(GPIOE->IDR, GPIO_IDR_ID5) == 0U) {
            now_btn4 = 1U;
        } else {
            now_btn4 = 0U;
        }

        if ((now_btn4 != 0U) && (prev_btn4 == 0U)) {
            delay_cycles(50000U);
            if (READ_BIT(GPIOE->IDR, GPIO_IDR_ID5) == 0U) {
                press_step++;
                if (press_step > 5U) {
                    press_step = 1U;
                }
                apply_step(press_step);
            }
        }
        prev_btn4 = now_btn4;

        update_channels();
    }
}
\\\\\\\\\\\\\\\\\\\\\\\\\\\\
#include <stdint.h>

/* Режимы каналов: 0 - вход, 1 - выход */
#define MODE_INPUT          0U
#define MODE_OUTPUT         1U

#define RCC_AHB1ENR         (*(volatile uint32_t*)(0x40023800UL + 0x30UL))

#define GPIOB_MODER         (*(volatile uint32_t*)(0x40020400UL + 0x00UL))
#define GPIOB_OTYPER        (*(volatile uint32_t*)(0x40020400UL + 0x04UL))
#define GPIOB_BSRR          (*(volatile uint32_t*)(0x40020400UL + 0x18UL))

#define GPIOE_MODER         (*(volatile uint32_t*)(0x40021000UL + 0x00UL))
#define GPIOE_OTYPER        (*(volatile uint32_t*)(0x40021000UL + 0x04UL))
#define GPIOE_OSPEEDR       (*(volatile uint32_t*)(0x40021000UL + 0x08UL))
#define GPIOE_PUPDR         (*(volatile uint32_t*)(0x40021000UL + 0x0CUL))
#define GPIOE_IDR           (*(volatile uint32_t*)(0x40021000UL + 0x10UL))
#define GPIOE_BSRR          (*(volatile uint32_t*)(0x40021000UL + 0x18UL))

#define RCC_GPIOB_EN        0x00000002UL
#define RCC_GPIOE_EN        0x00000010UL

#define PIN_PE2             (1UL << 2U)
#define PIN_PE3             (1UL << 3U)
#define PIN_PE4             (1UL << 4U)
#define PIN_PE5             (1UL << 5U)

#define PIN_PB0             (1UL << 0U)
#define PIN_PB7             (1UL << 7U)
#define PIN_PB14            (1UL << 14U)

#define PE2_SET             (1UL << 2U)
#define PE2_RESET           (1UL << 18U)
#define PE3_SET             (1UL << 3U)
#define PE3_RESET           (1UL << 19U)
#define PE4_SET             (1UL << 4U)
#define PE4_RESET           (1UL << 20U)

#define PB0_SET             (1UL << 0U)
#define PB0_RESET           (1UL << 16U)
#define PB7_SET             (1UL << 7U)
#define PB7_RESET           (1UL << 23U)
#define PB14_SET            (1UL << 14U)
#define PB14_RESET          (1UL << 30U)

#define SET_BIT(REG, BIT)   ((REG) |= (BIT))
#define CLEAR_BIT(REG, BIT) ((REG) &= ~(BIT))
#define READ_BIT(REG, BIT)  ((REG) & (BIT))

static uint8_t ch1_mode = MODE_INPUT;
static uint8_t ch2_mode = MODE_INPUT;
static uint8_t ch3_mode = MODE_INPUT;
static uint8_t press_step = 0U;

static void delay_cycles(volatile uint32_t count)
{
    while (count > 0U) {
        count--;
    }
}

static void set_ch1_mode(uint8_t mode)
{
    ch1_mode = mode;
    SET_BIT(GPIOB_BSRR, PB0_RESET);

    CLEAR_BIT(GPIOE_MODER, (3UL << (2U * 2U)));
    CLEAR_BIT(GPIOE_PUPDR, (3UL << (2U * 2U)));

    if (mode == MODE_OUTPUT) {
        SET_BIT(GPIOE_MODER, (1UL << (2U * 2U)));
        CLEAR_BIT(GPIOE_OTYPER, PIN_PE2);
        CLEAR_BIT(GPIOE_OSPEEDR, (3UL << (2U * 2U)));
        SET_BIT(GPIOE_BSRR, PE2_SET);
    } else {
        SET_BIT(GPIOE_PUPDR, (1UL << (2U * 2U)));
        SET_BIT(GPIOE_BSRR, PE2_RESET);
    }
}

static void set_ch2_mode(uint8_t mode)
{
    ch2_mode = mode;
    SET_BIT(GPIOB_BSRR, PB7_RESET);

    CLEAR_BIT(GPIOE_MODER, (3UL << (3U * 2U)));
    CLEAR_BIT(GPIOE_PUPDR, (3UL << (3U * 2U)));

    if (mode == MODE_OUTPUT) {
        SET_BIT(GPIOE_MODER, (1UL << (3U * 2U)));
        CLEAR_BIT(GPIOE_OTYPER, PIN_PE3);
        CLEAR_BIT(GPIOE_OSPEEDR, (3UL << (3U * 2U)));
        SET_BIT(GPIOE_BSRR, PE3_SET);
    } else {
        SET_BIT(GPIOE_PUPDR, (1UL << (3U * 2U)));
        SET_BIT(GPIOE_BSRR, PE3_RESET);
    }
}

static void set_ch3_mode(uint8_t mode)
{
    ch3_mode = mode;
    SET_BIT(GPIOB_BSRR, PB14_RESET);

    CLEAR_BIT(GPIOE_MODER, (3UL << (4U * 2U)));
    CLEAR_BIT(GPIOE_PUPDR, (3UL << (4U * 2U)));

    if (mode == MODE_OUTPUT) {
        SET_BIT(GPIOE_MODER, (1UL << (4U * 2U)));
        CLEAR_BIT(GPIOE_OTYPER, PIN_PE4);
        CLEAR_BIT(GPIOE_OSPEEDR, (3UL << (4U * 2U)));
        SET_BIT(GPIOE_BSRR, PE4_SET);
    } else {
        SET_BIT(GPIOE_PUPDR, (1UL << (4U * 2U)));
        SET_BIT(GPIOE_BSRR, PE4_RESET);
    }
}

static void hardware_init(void)
{
    SET_BIT(RCC_AHB1ENR, (RCC_GPIOB_EN | RCC_GPIOE_EN));

    CLEAR_BIT(GPIOE_MODER, (3UL << (5U * 2U)));
    CLEAR_BIT(GPIOE_PUPDR, (3UL << (5U * 2U)));
    SET_BIT(GPIOE_PUPDR, (1UL << (5U * 2U)));

    CLEAR_BIT(GPIOB_MODER, (3UL << (0U * 2U)));
    SET_BIT(GPIOB_MODER, (1UL << (0U * 2U)));
    CLEAR_BIT(GPIOB_OTYPER, PIN_PB0);
    SET_BIT(GPIOB_BSRR, PB0_RESET);

    CLEAR_BIT(GPIOB_MODER, (3UL << (7U * 2U)));
    SET_BIT(GPIOB_MODER, (1UL << (7U * 2U)));
    CLEAR_BIT(GPIOB_OTYPER, PIN_PB7);
    SET_BIT(GPIOB_BSRR, PB7_RESET);

    CLEAR_BIT(GPIOB_MODER, (3UL << (14U * 2U)));
    SET_BIT(GPIOB_MODER, (1UL << (14U * 2U)));
    CLEAR_BIT(GPIOB_OTYPER, PIN_PB14);
    SET_BIT(GPIOB_BSRR, PB14_RESET);

    set_ch1_mode(MODE_INPUT);
    set_ch2_mode(MODE_INPUT);
    set_ch3_mode(MODE_INPUT);
}

static void apply_step(uint8_t step)
{
    switch (step) {
        case 1U:
            set_ch1_mode(MODE_OUTPUT);
            set_ch2_mode(MODE_INPUT);
            set_ch3_mode(MODE_INPUT);
            break;
        case 2U:
            set_ch1_mode(MODE_INPUT);
            set_ch2_mode(MODE_OUTPUT);
            set_ch3_mode(MODE_INPUT);
            break;
        case 3U:
            set_ch1_mode(MODE_INPUT);
            set_ch2_mode(MODE_INPUT);
            set_ch3_mode(MODE_OUTPUT);
            break;
        case 4U:
            set_ch1_mode(MODE_INPUT);
            set_ch2_mode(MODE_INPUT);
            set_ch3_mode(MODE_INPUT);
            break;
        case 5U:
            set_ch1_mode(MODE_OUTPUT);
            set_ch2_mode(MODE_OUTPUT);
            set_ch3_mode(MODE_OUTPUT);
            break;
        default:
            break;
    }
}

static void update_channels(void)
{
    if (ch1_mode == MODE_OUTPUT) {
        SET_BIT(GPIOE_BSRR, PE2_SET);
        SET_BIT(GPIOB_BSRR, PB0_SET);
    } else {
        SET_BIT(GPIOE_BSRR, PE2_RESET);
        if (READ_BIT(GPIOE_IDR, PIN_PE2) == 0U) {
            SET_BIT(GPIOB_BSRR, PB0_SET);
        } else {
            SET_BIT(GPIOB_BSRR, PB0_RESET);
        }
    }

    if (ch2_mode == MODE_OUTPUT) {
        SET_BIT(GPIOE_BSRR, PE3_SET);
        SET_BIT(GPIOB_BSRR, PB7_SET);
    } else {
        SET_BIT(GPIOE_BSRR, PE3_RESET);
        if (READ_BIT(GPIOE_IDR, PIN_PE3) == 0U) {
            SET_BIT(GPIOB_BSRR, PB7_SET);
        } else {
            SET_BIT(GPIOB_BSRR, PB7_RESET);
        }
    }

    if (ch3_mode == MODE_OUTPUT) {
        SET_BIT(GPIOE_BSRR, PE4_SET);
        SET_BIT(GPIOB_BSRR, PB14_SET);
    } else {
        SET_BIT(GPIOE_BSRR, PE4_RESET);
        if (READ_BIT(GPIOE_IDR, PIN_PE4) == 0U) {
            SET_BIT(GPIOB_BSRR, PB14_SET);
        } else {
            SET_BIT(GPIOB_BSRR, PB14_RESET);
        }
    }
}

int main(void)
{
    uint8_t prev_btn4 = 0U;
    uint8_t now_btn4 = 0U;

    hardware_init();

    while (1) {
        if (READ_BIT(GPIOE_IDR, PIN_PE5) == 0U) {
            now_btn4 = 1U;
        } else {
            now_btn4 = 0U;
        }

        if ((now_btn4 != 0U) && (prev_btn4 == 0U)) {
            delay_cycles(50000U);
            if (READ_BIT(GPIOE_IDR, PIN_PE5) == 0U) {
                press_step++;
                if (press_step > 5U) {
                    press_step = 1U;
                }
                apply_step(press_step);
            }
        }
        prev_btn4 = now_btn4;

        update_channels();
    }
}

\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\\

#include <stdint.h>

static uint8_t ch1_mode = 0U; /* 0 - вход, 1 - выход */
static uint8_t ch2_mode = 0U;
static uint8_t ch3_mode = 0U;
static uint8_t press_step = 0U;

static void delay_cycles(volatile uint32_t count)
{
    while (count > 0U) {
        count--;
    }
}

static void set_ch1_mode(uint8_t mode)
{
    ch1_mode = mode;
    *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << (0U + 16U));

    *(volatile uint32_t*)(0x40021000UL + 0x00UL) &= ~(3UL << (2U * 2U));
    *(volatile uint32_t*)(0x40021000UL + 0x0CUL) &= ~(3UL << (2U * 2U));

    if (mode == 1U) {
        *(volatile uint32_t*)(0x40021000UL + 0x00UL) |=  (1UL << (2U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x04UL) &= ~(1UL << 2U);
        *(volatile uint32_t*)(0x40021000UL + 0x08UL) &= ~(3UL << (2U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) =  (1UL << 2U);
    } else {
        *(volatile uint32_t*)(0x40021000UL + 0x0CUL) |=  (1UL << (2U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) =  (1UL << (2U + 16U));
    }
}

static void set_ch2_mode(uint8_t mode)
{
    ch2_mode = mode;
    *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << (7U + 16U));

    *(volatile uint32_t*)(0x40021000UL + 0x00UL) &= ~(3UL << (3U * 2U));
    *(volatile uint32_t*)(0x40021000UL + 0x0CUL) &= ~(3UL << (3U * 2U));

    if (mode == 1U) {
        *(volatile uint32_t*)(0x40021000UL + 0x00UL) |=  (1UL << (3U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x04UL) &= ~(1UL << 3U);
        *(volatile uint32_t*)(0x40021000UL + 0x08UL) &= ~(3UL << (3U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) =  (1UL << 3U);
    } else {
        *(volatile uint32_t*)(0x40021000UL + 0x0CUL) |=  (1UL << (3U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) =  (1UL << (3U + 16U));
    }
}

static void set_ch3_mode(uint8_t mode)
{
    ch3_mode = mode;
    *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << (14U + 16U));

    *(volatile uint32_t*)(0x40021000UL + 0x00UL) &= ~(3UL << (4U * 2U));
    *(volatile uint32_t*)(0x40021000UL + 0x0CUL) &= ~(3UL << (4U * 2U));

    if (mode == 1U) {
        *(volatile uint32_t*)(0x40021000UL + 0x00UL) |=  (1UL << (4U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x04UL) &= ~(1UL << 4U);
        *(volatile uint32_t*)(0x40021000UL + 0x08UL) &= ~(3UL << (4U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) =  (1UL << 4U);
    } else {
        *(volatile uint32_t*)(0x40021000UL + 0x0CUL) |=  (1UL << (4U * 2U));
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) =  (1UL << (4U + 16U));
    }
}

static void hardware_init(void)
{
    *(volatile uint32_t*)(0x40023800UL + 0x30UL) |= (0x02UL | 0x10UL);

    /* Кнопка BTN4 (PE5) на вход с pull-up */
    *(volatile uint32_t*)(0x40021000UL + 0x00UL) &= ~(3UL << (5U * 2U));
    *(volatile uint32_t*)(0x40021000UL + 0x0CUL) &= ~(3UL << (5U * 2U));
    *(volatile uint32_t*)(0x40021000UL + 0x0CUL) |=  (1UL << (5U * 2U));

    /* Встроенные светодиоды PB0, PB7, PB14 на выход push-pull */
    *(volatile uint32_t*)(0x40020400UL + 0x00UL) &= ~(3UL << (0U * 2U));
    *(volatile uint32_t*)(0x40020400UL + 0x00UL) |=  (1UL << (0U * 2U));
    *(volatile uint32_t*)(0x40020400UL + 0x04UL) &= ~(1UL << 0U);
    *(volatile uint32_t*)(0x40020400UL + 0x18UL) =  (1UL << (0U + 16U));

    *(volatile uint32_t*)(0x40020400UL + 0x00UL) &= ~(3UL << (7U * 2U));
    *(volatile uint32_t*)(0x40020400UL + 0x00UL) |=  (1UL << (7U * 2U));
    *(volatile uint32_t*)(0x40020400UL + 0x04UL) &= ~(1UL << 7U);
    *(volatile uint32_t*)(0x40020400UL + 0x18UL) =  (1UL << (7U + 16U));

    *(volatile uint32_t*)(0x40020400UL + 0x00UL) &= ~(3UL << (14U * 2U));
    *(volatile uint32_t*)(0x40020400UL + 0x00UL) |=  (1UL << (14U * 2U));
    *(volatile uint32_t*)(0x40020400UL + 0x04UL) &= ~(1UL << 14U);
    *(volatile uint32_t*)(0x40020400UL + 0x18UL) =  (1UL << (14U + 16U));

    set_ch1_mode(0U);
    set_ch2_mode(0U);
    set_ch3_mode(0U);
}

static void apply_step(uint8_t step)
{
    switch (step) {
        case 1U:
            set_ch1_mode(1U);
            set_ch2_mode(0U);
            set_ch3_mode(0U);
            break;
        case 2U:
            set_ch1_mode(0U);
            set_ch2_mode(1U);
            set_ch3_mode(0U);
            break;
        case 3U:
            set_ch1_mode(0U);
            set_ch2_mode(0U);
            set_ch3_mode(1U);
            break;
        case 4U:
            set_ch1_mode(0U);
            set_ch2_mode(0U);
            set_ch3_mode(0U);
            break;
        case 5U:
            set_ch1_mode(1U);
            set_ch2_mode(1U);
            set_ch3_mode(1U);
            break;
        default:
            break;
    }
}

static void update_channels(void)
{
    if (ch1_mode == 1U) {
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) = (1UL << 2U);
        *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << 0U);
    } else {
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) = (1UL << (2U + 16U));
        if (((*(volatile uint32_t*)(0x40021000UL + 0x10UL)) & (1UL << 2U)) == 0U) {
            *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << 0U);
        } else {
            *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << (0U + 16U));
        }
    }

    if (ch2_mode == 1U) {
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) = (1UL << 3U);
        *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << 7U);
    } else {
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) = (1UL << (3U + 16U));
        if (((*(volatile uint32_t*)(0x40021000UL + 0x10UL)) & (1UL << 3U)) == 0U) {
            *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << 7U);
        } else {
            *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << (7U + 16U));
        }
    }

    if (ch3_mode == 1U) {
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) = (1UL << 4U);
        *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << 14U);
    } else {
        *(volatile uint32_t*)(0x40021000UL + 0x18UL) = (1UL << (4U + 16U));
        if (((*(volatile uint32_t*)(0x40021000UL + 0x10UL)) & (1UL << 4U)) == 0U) {
            *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << 14U);
        } else {
            *(volatile uint32_t*)(0x40020400UL + 0x18UL) = (1UL << (14U + 16U));
        }
    }
}

int main(void)
{
    uint8_t prev_btn4 = 0U;
    uint8_t now_btn4 = 0U;

    hardware_init();

    while (1) {
        if (((*(volatile uint32_t*)(0x40021000UL + 0x10UL)) & (1UL << 5U)) == 0U) {
            now_btn4 = 1U;
        } else {
            now_btn4 = 0U;
        }

        if ((now_btn4 != 0U) && (prev_btn4 == 0U)) {
            delay_cycles(50000U);
            if (((*(volatile uint32_t*)(0x40021000UL + 0x10UL)) & (1UL << 5U)) == 0U) {
                press_step++;
                if (press_step > 5U) {
                    press_step = 1U;
                }
                apply_step(press_step);
            }
        }
        prev_btn4 = now_btn4;

        update_channels();
    }
}