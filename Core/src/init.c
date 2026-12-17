#include "init.h"

/*
 * NUCLEO-F429ZI
 * LED1–LED3 — штатные LD1–LD3.
 * LED4–LED6 — внешние на A0 (PA3), A1 (PC0), A2 (PC3).
 * Для каждого внешнего LED: контакт → 330 Ом → анод, катод → GND.
 * B1 — штатная USER (PC13).
 * B2 — нормально разомкнутая кнопка между A3 (PF3) и 3,3 В.
 */

enum { B1_LINE = 13, B2_LINE = 3, IRQ_PRIORITY = 2 };

#define B1_PIN      (1u << B1_LINE)
#define B2_PIN      (1u << B2_LINE)
#define BUTTON_PINS (B1_PIN | B2_PIN)

typedef struct {
    GPIO_TypeDef *port;
    uint8_t pin;
} LedPin;

static const LedPin led_pins[LED_COUNT] = {
    { GPIOB,  0 },  /* LD1 */
    { GPIOB,  7 },  /* LD2 */
    { GPIOB, 14 },  /* LD3 */
    { GPIOA,  3 },  /* A0 */
    { GPIOC,  0 },  /* A1 */
    { GPIOC,  3 }   /* A2 */
};

static volatile uint32_t button_edges;

static void clock_init(void)
{
    RCC->CR |= RCC_CR_HSION;
    while ((RCC->CR & RCC_CR_HSIRDY) == 0u) {}

    RCC->CFGR &= ~RCC_CFGR_SW;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {}

    RCC->CR &= ~RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) != 0u) {}

    RCC->APB1ENR |= RCC_APB1ENR_PWREN;
    (void)RCC->APB1ENR;
    PWR->CR |= PWR_CR_VOS;

    FLASH->ACR = FLASH_ACR_PRFTEN | FLASH_ACR_ICEN | FLASH_ACR_DCEN
                 | FLASH_ACR_LATENCY_5WS;
    while ((FLASH->ACR & FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_5WS) {}

    /* HSI 16 МГц / 8 × 168 / 2 = 168 МГц. */
    RCC->PLLCFGR = (RCC->PLLCFGR & ~(RCC_PLLCFGR_PLLSRC |
                     RCC_PLLCFGR_PLLM | RCC_PLLCFGR_PLLN |
                     RCC_PLLCFGR_PLLP | RCC_PLLCFGR_PLLQ))
                 | 8u | (168u << RCC_PLLCFGR_PLLN_Pos)
                 | (7u << RCC_PLLCFGR_PLLQ_Pos);

    RCC->CFGR = (RCC->CFGR & ~(RCC_CFGR_HPRE |
                              RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2))
              | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2;

    RCC->CR |= RCC_CR_PLLON;
    while ((RCC->CR & RCC_CR_PLLRDY) == 0u) {}
    while ((PWR->CSR & PWR_CSR_VOSRDY) == 0u) {}

    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_SW) | RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {}

    SystemCoreClockUpdate();
}

static void button_gpio_init(GPIO_TypeDef *port, unsigned pin)
{
    unsigned shift = 2u * pin;
    port->MODER &= ~(3u << shift);
    port->PUPDR = (port->PUPDR & ~(3u << shift)) | (2u << shift);
}

static void gpio_init(void)
{
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN
                 | RCC_AHB1ENR_GPIOCEN | RCC_AHB1ENR_GPIOFEN;
    (void)RCC->AHB1ENR;

    for (unsigned i = 0; i < LED_COUNT; ++i) {
        GPIO_TypeDef *port = led_pins[i].port;
        unsigned pin = led_pins[i].pin;
        unsigned shift = 2u * pin;
        uint32_t field = 3u << shift;

        port->BSRR = 1u << (pin + 16u);
        port->OTYPER &= ~(1u << pin);
        port->OSPEEDR &= ~field;
        port->PUPDR &= ~field;
        port->MODER = (port->MODER & ~field) | (1u << shift);
    }

    button_gpio_init(GPIOC, B1_LINE);
    button_gpio_init(GPIOF, B2_LINE);
}

static void exti_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_SYSCFGEN;
    (void)RCC->APB2ENR;

    SYSCFG->EXTICR[0] = (SYSCFG->EXTICR[0] & ~SYSCFG_EXTICR1_EXTI3)
                     | SYSCFG_EXTICR1_EXTI3_PF;
    SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~SYSCFG_EXTICR4_EXTI13)
                     | SYSCFG_EXTICR4_EXTI13_PC;

    EXTI->RTSR |= BUTTON_PINS;
    EXTI->FTSR |= BUTTON_PINS;
    EXTI->PR = BUTTON_PINS;
    EXTI->IMR |= BUTTON_PINS;

    NVIC_ClearPendingIRQ(EXTI3_IRQn);
    NVIC_ClearPendingIRQ(EXTI15_10_IRQn);
    NVIC_SetPriority(EXTI3_IRQn, IRQ_PRIORITY);
    NVIC_SetPriority(EXTI15_10_IRQn, IRQ_PRIORITY);
    NVIC_EnableIRQ(EXTI3_IRQn);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

static void capture_edge(uint32_t pin)
{
    uint32_t pending = EXTI->PR & pin;
    EXTI->PR = pending;
    button_edges |= pending;
    __DSB();
}

void EXTI3_IRQHandler(void)
{
    capture_edge(B2_PIN);
}

void EXTI15_10_IRQHandler(void)
{
    capture_edge(B1_PIN);
}

void LED_Write(uint8_t mask)
{
    for (unsigned i = 0; i < LED_COUNT; ++i) {
        uint32_t pin = 1u << led_pins[i].pin;
        led_pins[i].port->BSRR = (mask & (1u << i)) ? pin : (pin << 16);
    }
}

uint8_t BTN_GetLevels(void)
{
    return ((GPIOC->IDR & B1_PIN) ? BUTTON_1 : 0u)
         | ((GPIOF->IDR & B2_PIN) ? BUTTON_2 : 0u);
}

uint8_t BTN_GetEdges(void)
{
    uint32_t pending = button_edges;
    button_edges = 0;

    return ((pending & B1_PIN) ? BUTTON_1 : 0u)
         | ((pending & B2_PIN) ? BUTTON_2 : 0u);
}

void Board_Init(void)
{
    clock_init();
    gpio_init();

    /* Одинаковый приоритет EXTI и SysTick защищает button_edges. */
    __disable_irq();
    exti_init();

    SysTick->LOAD = SystemCoreClock / 1000u - 1u;
    SysTick->VAL = 0u;
    NVIC_SetPriority(SysTick_IRQn, IRQ_PRIORITY);
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk
                  | SysTick_CTRL_ENABLE_Msk;

    __enable_irq();
}