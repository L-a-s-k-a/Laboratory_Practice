#include "init.h"

enum { DEBOUNCE_MS = 30 };

volatile uint32_t global_tick_count = 0;
volatile uint8_t btn_mode = 0;
volatile uint8_t btn_freq = 0;
volatile uint8_t btn_select = 0;

#define BUTTON_LINES (EXTI_PR_PR12 | EXTI_PR_PR14 | EXTI_PR_PR15)

typedef struct {
    GPIO_TypeDef *port;
    uint8_t number;
} Pin;

static const Pin led_pins[LED_COUNT] = {
    {GPIOB, 1}, {GPIOB, 6}, {GPIOB, 2},
    {GPIOD, 13}, {GPIOD, 12}, {GPIOD, 11}
};
static const Pin button_pins[BUTTON_COUNT] = {
    {GPIOD, 14}, {GPIOD, 15}, {GPIOF, 12}
};
static volatile uint32_t button_edges;

/* HSI 16 МГц → PLL (/8 ×180 /2) → HCLK 180 МГц. */
void RCC_Config(void)
{
    SET_BIT(RCC->CR, RCC_CR_HSION);
    while (READ_BIT(RCC->CR, RCC_CR_HSIRDY) == 0u) {
    }

    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_HSI);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_HSI) {
    }
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);
    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) != 0u) {
    }

    SET_BIT(RCC->APB1ENR, RCC_APB1ENR_PWREN);
    (void)RCC->APB1ENR;
    SET_BIT(PWR->CR, PWR_CR_VOS);  /* VOS = 0b11, Scale 1. */

    const uint32_t pll_fields = RCC_PLLCFGR_PLLM | RCC_PLLCFGR_PLLN |
                                RCC_PLLCFGR_PLLP | RCC_PLLCFGR_PLLSRC |
                                RCC_PLLCFGR_PLLQ;
    const uint32_t pll_values = (8u << RCC_PLLCFGR_PLLM_Pos) |
                                (180u << RCC_PLLCFGR_PLLN_Pos) |
                                (8u << RCC_PLLCFGR_PLLQ_Pos);
    MODIFY_REG(RCC->PLLCFGR, pll_fields, pll_values);
    SET_BIT(RCC->CR, RCC_CR_PLLON);

    SET_BIT(PWR->CR, PWR_CR_ODEN);
    while (READ_BIT(PWR->CSR, PWR_CSR_ODRDY) == 0u) {
    }
    SET_BIT(PWR->CR, PWR_CR_ODSWEN);
    while (READ_BIT(PWR->CSR, PWR_CSR_ODSWRDY) == 0u) {
    }

    /* Flash 5 WS при питании платы 3,3 В. Шины: 180 / 45 / 90 МГц. */
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
    while (READ_BIT(FLASH->ACR, FLASH_ACR_LATENCY) != FLASH_ACR_LATENCY_5WS) {
    }
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE | RCC_CFGR_PPRE1 | RCC_CFGR_PPRE2,
               RCC_CFGR_HPRE_DIV1 | RCC_CFGR_PPRE1_DIV4 | RCC_CFGR_PPRE2_DIV2);

    while (READ_BIT(RCC->CR, RCC_CR_PLLRDY) == 0u) {
    }
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    while (READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
    }
    SystemCoreClockUpdate();
}

/* PB1, PB6, PB2, PD13, PD12, PD11 — LED. PD14, PD15, PF12 — К1, К2, К3. */
void GPIO_Config(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIODEN | RCC_AHB1ENR_GPIOFEN);
    (void)RCC->AHB1ENR;

    for (unsigned i = 0; i < LED_COUNT; ++i) {
        const Pin pin = led_pins[i];
        const unsigned shift = 2u * pin.number;
        pin.port->BSRR = 1u << (pin.number + 16u);
        CLEAR_BIT(pin.port->OTYPER, 1u << pin.number);
        CLEAR_BIT(pin.port->PUPDR, 3u << shift);
        CLEAR_BIT(pin.port->OSPEEDR, 3u << shift);
        MODIFY_REG(pin.port->MODER, 3u << shift, 1u << shift);
    }

    for (unsigned i = 0; i < BUTTON_COUNT; ++i) {
        const Pin pin = button_pins[i];
        const unsigned shift = 2u * pin.number;
        CLEAR_BIT(pin.port->MODER, 3u << shift);
        MODIFY_REG(pin.port->PUPDR, 3u << shift, 1u << shift);
    }
}

void EXTI_Config(void)
{
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN);
    (void)RCC->APB2ENR;

    MODIFY_REG(SYSCFG->EXTICR[3],
               SYSCFG_EXTICR4_EXTI12 | SYSCFG_EXTICR4_EXTI14 | SYSCFG_EXTICR4_EXTI15,
               SYSCFG_EXTICR4_EXTI12_PF | SYSCFG_EXTICR4_EXTI14_PD | SYSCFG_EXTICR4_EXTI15_PD);

    CLEAR_BIT(EXTI->IMR, BUTTON_LINES);
    CLEAR_BIT(EXTI->RTSR, BUTTON_LINES);
    SET_BIT(EXTI->FTSR, BUTTON_LINES);
    EXTI->PR = BUTTON_LINES;

    NVIC_ClearPendingIRQ(EXTI15_10_IRQn);
    NVIC_SetPriority(EXTI15_10_IRQn, 1);
    SET_BIT(EXTI->IMR, BUTTON_LINES);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

void LED_WriteMask(uint8_t mask)
{
    uint32_t bsrr_b = 0;
    uint32_t bsrr_d = 0;
    for (unsigned i = 0; i < LED_COUNT; ++i) {
        const Pin pin = led_pins[i];
        const unsigned offset = (mask & (1u << i)) ? 0u : 16u;
        const uint32_t command = 1u << (pin.number + offset);
        if (pin.port == GPIOB) {
            bsrr_b |= command;
        } else {
            bsrr_d |= command;
        }
    }
    GPIOB->BSRR = bsrr_b;
    GPIOD->BSRR = bsrr_d;
}

/* При HCLK 180 МГц LOAD = 179999, прерывание раз в 1 мс. */
uint32_t SysTick_Init_Config(void)
{
    const uint32_t ticks = SystemCoreClock / 1000u;
    if (ticks == 0u || ticks - 1u > SysTick_LOAD_RELOAD_Msk) {
        return 1u;
    }

    SysTick->CTRL = 0u;
    SysTick->LOAD = ticks - 1u;
    SysTick->VAL = 0u;
    NVIC_SetPriority(SysTick_IRQn, 0);
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_TICKINT_Msk |
                    SysTick_CTRL_ENABLE_Msk;
    return 0u;
}

void SysTick_Handler(void)
{
    ++global_tick_count;
}

void EXTI15_10_IRQHandler(void)
{
    const uint32_t pending = EXTI->PR & BUTTON_LINES;
    EXTI->PR = pending;
    button_edges |= pending;
    __DSB();
}

/* btn_* — устойчивые уровни в терминах кнопки: 1 означает «нажата». */
uint8_t Buttons_ReadPressed(uint32_t now)
{
    static uint32_t changed_at[BUTTON_COUNT];
    static uint8_t candidate;
    static uint8_t stable;

    const uint32_t primask = __get_PRIMASK();
    __disable_irq();
    const uint32_t pending = button_edges | (EXTI->PR & BUTTON_LINES);
    const uint32_t port_d = GPIOD->IDR;
    const uint32_t port_f = GPIOF->IDR;
    button_edges = 0;
    __set_PRIMASK(primask);

    uint8_t pressed = 0;
    for (unsigned i = 0; i < BUTTON_COUNT; ++i) {
        const Pin pin = button_pins[i];
        const uint32_t input = pin.port == GPIOD ? port_d : port_f;
        const uint32_t line = 1u << pin.number;
        const uint8_t bit = 1u << i;
        const uint8_t raw = (input & line) == 0u ? bit : 0u;

        if ((pending & line) || ((candidate & bit) != raw)) {
            candidate = (candidate & ~bit) | raw;
            changed_at[i] = now;
        } else if ((stable & bit) != raw &&
                   (uint32_t)(now - changed_at[i]) >= DEBOUNCE_MS) {
            stable = (stable & ~bit) | raw;
            pressed |= raw;
        }
    }

    btn_mode = (stable >> MODE_BUTTON) & 1u;
    btn_freq = (stable >> RATE_BUTTON) & 1u;
    btn_select = (stable >> SELECT_BUTTON) & 1u;
    return pressed;
}
