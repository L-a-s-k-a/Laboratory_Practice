#include "init.h"

/* Адреса регистров */
#define RCC_AHB1ENR    (*(uint32_t*)(0x40023800UL + 0x30UL))

#define GPIOD_MODER    (*(uint32_t*)(0x40020C00UL + 0x00UL))
#define GPIOD_OTYPER   (*(uint32_t*)(0x40020C00UL + 0x04UL))
#define GPIOD_OSPEEDR  (*(uint32_t*)(0x40020C00UL + 0x08UL))
#define GPIOD_PUPDR    (*(uint32_t*)(0x40020C00UL + 0x0CUL))
#define GPIOD_IDR      (*(uint32_t*)(0x40020C00UL + 0x10UL))
#define GPIOD_BSRR     (*(uint32_t*)(0x40020C00UL + 0x18UL))

#define GPIOF_MODER    (*(uint32_t*)(0x40021400UL + 0x00UL))
#define GPIOF_OTYPER   (*(uint32_t*)(0x40021400UL + 0x04UL))
#define GPIOF_OSPEEDR  (*(uint32_t*)(0x40021400UL + 0x08UL))
#define GPIOF_PUPDR    (*(uint32_t*)(0x40021400UL + 0x0CUL))
#define GPIOF_IDR      (*(uint32_t*)(0x40021400UL + 0x10UL))
#define GPIOF_BSRR     (*(uint32_t*)(0x40021400UL + 0x18UL))

/* Внутренние функции */
static void pause(void)
{
    for (uint32_t i = 0; i < 1000000UL; i++) { }
}

static void Run0(uint8_t *count, bool *flag)
{
    GPIOD_BSRR |= 0x80000000UL;   /* PD15 OFF */
    GPIOF_BSRR |= 0x20000000UL;   /* PF13 OFF */
    GPIOF_BSRR |= 0x10000000UL;   /* PF12 OFF */
    if (*flag == false)
    {
        if ((GPIOD_IDR & 0x4000UL) != 0) { (*count)++; pause(); }
    }
    else
    {
        *flag = false;
    }
}

static void Run1(uint8_t *count, bool *flag)
{
    GPIOD_BSRR |= 0x8000UL;       /* PD15 ON  */
    GPIOF_BSRR |= 0x20000000UL;   /* PF13 OFF */
    GPIOF_BSRR |= 0x10000000UL;   /* PF12 OFF */
    if (*flag == false)
    {
        if ((GPIOD_IDR & 0x4000UL) != 0) { (*count)++; pause(); }
    }
    else
    {
        if ((GPIOD_IDR & 0x4000UL) != 0) { (*count)--; pause(); }
    }
}

static void Run2(uint8_t *count, bool *flag)
{
    GPIOD_BSRR |= 0x8000UL;       /* PD15 ON  */
    GPIOF_BSRR |= 0x20000000UL;   /* PF13 OFF */
    GPIOF_BSRR |= 0x1000UL;       /* PF12 ON  */
    if (*flag == false)
    {
        if ((GPIOD_IDR & 0x4000UL) != 0) { (*count)++; pause(); }
    }
    else
    {
        if ((GPIOD_IDR & 0x4000UL) != 0) { (*count)--; pause(); }
    }
}

static void Run3(uint8_t *count, bool *flag)
{
    GPIOD_BSRR |= 0x8000UL;       /* PD15 ON  */
    GPIOF_BSRR |= 0x2000UL;       /* PF13 ON  */
    GPIOF_BSRR |= 0x1000UL;       /* PF12 ON  */
    if (*flag == false)
    {
        if ((GPIOD_IDR & 0x4000UL) != 0) { *flag = true; pause(); }
    }
    else
    {
        if ((GPIOD_IDR & 0x4000UL) != 0) { (*count)--; pause(); }
    }
}

/* Публичные функции */
void GPIO_Ini(void)
{
    RCC_AHB1ENR |= 0x38;

    /* PD15 как output */
    GPIOD_MODER   &= ~0xC0000000UL; GPIOD_MODER   |= 0x40000000UL;
    GPIOD_OTYPER  &= ~0xC000UL;     GPIOD_OTYPER  |= 0x4000UL;
    GPIOD_OSPEEDR &= ~0xC0000000UL; GPIOD_OSPEEDR |= 0x40000000UL;
    GPIOD_PUPDR   &= ~0xC0000000UL;

    /* PF12, PF13 как output */
    GPIOF_MODER   &= ~0x0F000000UL; GPIOF_MODER   |= 0x05000000UL;
    GPIOF_OTYPER  &= ~0x3000UL;
    GPIOF_OSPEEDR &= ~0x0F000000UL; GPIOF_OSPEEDR |= 0x05000000UL;
    GPIOF_PUPDR   &= ~0x0F000000UL;
}

void Poll(bool *flag)
{
    if ((GPIOF_IDR & 0x4000UL) != 0)
    {
        if (*flag == false) { *flag = true;  pause(); }
        else                { *flag = false; pause(); }
    }
}

void Step(uint8_t *count, bool *flag)
{
    switch (*count)
    {
        case 0: Run0(count, flag); break;
        case 1: Run1(count, flag); break;
        case 2: Run2(count, flag); break;
        case 3: Run3(count, flag); break;
    }
}


/*
#include "init.h"

static void pause(void)
{
    for (uint32_t step = 0; step < DEBOUNCE_DELAY_CYCLES; step++) { }
}

static void Run0(uint8_t *count, bool *flag)
{
    SET_BITS(LED_D15_PORT_SET_RESET_REG, LED_D15_TURN_OFF);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F13_TURN_OFF);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F12_TURN_OFF);
    if (*flag == false)
    {
        if (IS_BIT_SET(LED_D15_PORT_INPUT_REG, BTN_D14_PIN_MASK))
        {
            (*count)++; pause();
        }
    }
    else
    {
        *flag = false;
    }
}

static void Run1(uint8_t *count, bool *flag)
{
    SET_BITS(LED_D15_PORT_SET_RESET_REG, LED_D15_TURN_ON);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F13_TURN_OFF);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F12_TURN_OFF);
    if (*flag == false)
    {
        if (IS_BIT_SET(LED_D15_PORT_INPUT_REG, BTN_D14_PIN_MASK))
        {
            (*count)++; pause();
        }
    }
    else
    {
        if (IS_BIT_SET(LED_D15_PORT_INPUT_REG, BTN_D14_PIN_MASK))
        {
            (*count)--; pause();
        }
    }
}

static void Run2(uint8_t *count, bool *flag)
{
    SET_BITS(LED_D15_PORT_SET_RESET_REG, LED_D15_TURN_ON);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F13_TURN_OFF);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F12_TURN_ON);
    if (*flag == false)
    {
        if (IS_BIT_SET(LED_D15_PORT_INPUT_REG, BTN_D14_PIN_MASK))
        {
            (*count)++; pause();
        }
    }
    else
    {
        if (IS_BIT_SET(LED_D15_PORT_INPUT_REG, BTN_D14_PIN_MASK))
        {
            (*count)--; pause();
        }
    }
}

static void Run3(uint8_t *count, bool *flag)
{
    SET_BITS(LED_D15_PORT_SET_RESET_REG, LED_D15_TURN_ON);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F13_TURN_ON);
    SET_BITS(LED_F12_F13_PORT_SET_RST_REG, LED_F12_TURN_ON);
    if (*flag == false)
    {
        if (IS_BIT_SET(LED_D15_PORT_INPUT_REG, BTN_D14_PIN_MASK))
        {
            *flag = true; pause();
        }
    }
    else
    {
        if (IS_BIT_SET(LED_D15_PORT_INPUT_REG, BTN_D14_PIN_MASK))
        {
            (*count)--; pause();
        }
    }
}

void GPIO_Ini(void)
{
    SET_BITS(CLOCK_AHB1_ENABLE_REG, ENABLE_PORTS_DEF_CLOCK);

    CLEAR_BITS(LED_D15_PORT_MODE_REG, LED_D15_MODE_MASK);
    SET_BITS(LED_D15_PORT_MODE_REG, LED_D15_OUTPUT_MODE);
    CLEAR_BITS(LED_D15_PORT_TYPE_REG, LED_D15_TYPE_MASK);
    SET_BITS(LED_D15_PORT_TYPE_REG, LED_D15_PUSH_PULL_MODE);
    CLEAR_BITS(LED_D15_PORT_SPEED_REG, LED_D15_SPEED_MASK);
    SET_BITS(LED_D15_PORT_SPEED_REG, LED_D15_MEDIUM_SPEED);
    CLEAR_BITS(LED_D15_PORT_PULL_REG, LED_D15_PULL_MASK);

    CLEAR_BITS(LED_F12_F13_PORT_MODE_REG, LED_F12_F13_MODE_MASK);
    SET_BITS(LED_F12_F13_PORT_MODE_REG, LED_F12_F13_OUTPUT_MODE);
    CLEAR_BITS(LED_F12_F13_PORT_TYPE_REG, LED_F12_F13_TYPE_MASK);
    CLEAR_BITS(LED_F12_F13_PORT_SPEED_REG, LED_F12_F13_SPEED_MASK);
    SET_BITS(LED_F12_F13_PORT_SPEED_REG, LED_F12_F13_MEDIUM_SPEED);
    CLEAR_BITS(LED_F12_F13_PORT_PULL_REG, LED_F12_F13_PULL_MASK);
}

void Poll(bool *flag)
{
    if (IS_BIT_SET(BTN_F14_PORT_INPUT_REG, BTN_F14_PIN_MASK))
    {
        if (*flag == false) { *flag = true;  pause(); }
        else                { *flag = false; pause(); }
    }
}

void Step(uint8_t *count, bool *flag)
{
    switch (*count)
    {
        case 0: Run0(count, flag); break;
        case 1: Run1(count, flag); break;
        case 2: Run2(count, flag); break;
        case 3: Run3(count, flag); break;
    }
}
*/




/*
#include "init.h"

static void pause(void)
{
    for (uint32_t i = 0; i < 1000000UL; i++) { }
}

static void Run0(uint8_t *count, bool *flag)
{
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BR15);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR12);
    if (*flag == false)
    {
        if (READ_BIT(GPIOD->IDR, GPIO_IDR_ID14) != 0U)
        {
            (*count)++; pause();
        }
    }
    else
    {
        *flag = false;
    }
}

static void Run1(uint8_t *count, bool *flag)
{
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS15);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR12);
    if (*flag == false)
    {
        if (READ_BIT(GPIOD->IDR, GPIO_IDR_ID14) != 0U)
        {
            (*count)++; pause();
        }
    }
    else
    {
        if (READ_BIT(GPIOD->IDR, GPIO_IDR_ID14) != 0U)
        {
            (*count)--; pause();
        }
    }
}

static void Run2(uint8_t *count, bool *flag)
{
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS15);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BR13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS12);
    if (*flag == false)
    {
        if (READ_BIT(GPIOD->IDR, GPIO_IDR_ID14) != 0U)
        {
            (*count)++; pause();
        }
    }
    else
    {
        if (READ_BIT(GPIOD->IDR, GPIO_IDR_ID14) != 0U)
        {
            (*count)--; pause();
        }
    }
}

static void Run3(uint8_t *count, bool *flag)
{
    SET_BIT(GPIOD->BSRR, GPIO_BSRR_BS15);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS13);
    SET_BIT(GPIOF->BSRR, GPIO_BSRR_BS12);
    if (*flag == false)
    {
        if (READ_BIT(GPIOD->IDR, GPIO_IDR_ID14) != 0U)
        {
            *flag = true; pause();
        }
    }
    else
    {
        if (READ_BIT(GPIOD->IDR, GPIO_IDR_ID14) != 0U)
        {
            (*count)--; pause();
        }
    }
}

void GPIO_Ini(void)
{
    SET_BIT(RCC->AHB1ENR,
            RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN);


    CLEAR_BIT(GPIOD->MODER, GPIO_MODER_MODE15_Msk);
    SET_BIT(GPIOD->MODER, GPIO_MODER_MODE15_0);

    CLEAR_BIT(GPIOD->OTYPER, GPIO_OTYPER_OT15 | GPIO_OTYPER_OT14);
    SET_BIT(GPIOD->OTYPER, GPIO_OTYPER_OT14);

    CLEAR_BIT(GPIOD->OSPEEDR, GPIO_OSPEEDER_OSPEEDR15_Msk);
    SET_BIT(GPIOD->OSPEEDR, GPIO_OSPEEDER_OSPEEDR15_0);

    CLEAR_BIT(GPIOD->PUPDR, GPIO_PUPDR_PUPDR15_Msk);


    CLEAR_BIT(GPIOF->MODER,
              GPIO_MODER_MODE12_Msk | GPIO_MODER_MODE13_Msk);
    SET_BIT(GPIOF->MODER,
            GPIO_MODER_MODE12_0 | GPIO_MODER_MODE13_0);

    CLEAR_BIT(GPIOF->OTYPER, GPIO_OTYPER_OT12 | GPIO_OTYPER_OT13);

    CLEAR_BIT(GPIOF->OSPEEDR,
              GPIO_OSPEEDER_OSPEEDR12_Msk | GPIO_OSPEEDER_OSPEEDR13_Msk);
    SET_BIT(GPIOF->OSPEEDR,
            GPIO_OSPEEDER_OSPEEDR12_0 | GPIO_OSPEEDER_OSPEEDR13_0);

    CLEAR_BIT(GPIOF->PUPDR,
              GPIO_PUPDR_PUPDR12_Msk | GPIO_PUPDR_PUPDR13_Msk);
}

void Poll(bool *flag)
{
    if (READ_BIT(GPIOF->IDR, GPIO_IDR_ID14) != 0U)
    {
        if (*flag == false) { *flag = true;  pause(); }
        else                { *flag = false; pause(); }
    }
}

void Step(uint8_t *count, bool *flag)
{
    switch (*count)
    {
        case 0: Run0(count, flag); break;
        case 1: Run1(count, flag); break;
        case 2: Run2(count, flag); break;
        case 3: Run3(count, flag); break;
    }
}
*/