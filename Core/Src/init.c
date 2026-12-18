#include "init.h"
#define REG32(addr) (*(volatile uint32_t *)(uintptr_t)(addr))
#define RCC_CR       REG32(0x40023800u)
#define RCC_CFGR     REG32(0x40023808u)
#define RCC_AHB1ENR  REG32(0x40023830u)
#define RCC_APB1ENR  REG32(0x40023840u)
#define RCC_APB1RSTR REG32(0x40023820u)
#define RCC_DCKCFGR  REG32(0x4002388Cu)
#define GPIOA 0x40020000u
#define GPIOB 0x40020400u
#define GPIOC 0x40020800u
#define GPIOD 0x40020C00u
#define GPIOF 0x40021400u
#define GPIO_MODER(p)   REG32((p)+0x00u)
#define GPIO_OTYPER(p)  REG32((p)+0x04u)
#define GPIO_OSPEEDR(p) REG32((p)+0x08u)
#define GPIO_PUPDR(p)   REG32((p)+0x0Cu)
#define GPIO_IDR(p)     REG32((p)+0x10u)
#define GPIO_BSRR(p)    REG32((p)+0x18u)
#define TIM2 0x40000000u
#define TIM3 0x40000400u
#define TIM_CR1(t)  REG32((t)+0x00u)
#define TIM_DIER(t) REG32((t)+0x0Cu)
#define TIM_SR(t)   REG32((t)+0x10u)
#define TIM_EGR(t)  REG32((t)+0x14u)
#define TIM_CNT(t)  REG32((t)+0x24u)
#define TIM_PSC(t)  REG32((t)+0x28u)
#define TIM_ARR(t)  REG32((t)+0x2Cu)
#define NVIC_ISER0 REG32(0xE000E100u)
#define NVIC_ICPR0 REG32(0xE000E280u)
#define TIM2_IRQ 28u
#define TIM3_IRQ 29u

typedef struct { uint32_t port; uint32_t pin; } Pin;
static const Pin leds[LED_COUNT] = {
    {GPIOA,3}, {GPIOC,0}, {GPIOC,3}, {GPIOF,3}, {GPIOF,5}, {GPIOF,10}
};
static const Pin buttons[BUTTON_COUNT] = {{GPIOD,6}, {GPIOD,7}};

void led_write(uint32_t index, bool on)
{
    const Pin p = leds[index];
    bool high = (on == (LED_ACTIVE_HIGH != 0u));
    GPIO_BSRR(p.port) = 1u << (p.pin + (high ? 0u : 16u));
}

bool button_read(uint32_t index)
{
    const Pin p = buttons[index];
    bool high = (GPIO_IDR(p.port) & (1u << p.pin)) != 0u;
    return BUTTON_ACTIVE_LOW ? !high : high;
}

static void timer_init(uint32_t timer)
{
    TIM_CR1(timer) = 0u;
    TIM_DIER(timer) = 0u;
    /* 16 MHz / (159 + 1) / (99 + 1) = 1 kHz. */
    TIM_PSC(timer) = 159u;
    TIM_ARR(timer) = 99u;
    TIM_EGR(timer) = 1u; /* UG: загрузить предделитель */
    TIM_SR(timer) = 0u;  /* убрать UIF, созданный UG */
    TIM_CNT(timer) = 0u;
    TIM_DIER(timer) = 1u; /* UIE */
}

void hardware_init(void)
{
    /* HSI = 16 MHz; AHB и APB1/APB2 без деления. */
    RCC_CR |= 1u;
    while ((RCC_CR & 2u) == 0u) {}
    RCC_CFGR &= ~3u;
    while ((RCC_CFGR & (3u << 2)) != 0u) {}
    RCC_CFGR &= ~((15u << 4) | (7u << 10) | (7u << 13));
    RCC_DCKCFGR &= ~(1u << 24); /* TIMPRE = 0 */
    RCC_AHB1ENR |= (1u << 0) | (1u << 2) | (1u << 3) | (1u << 5);
    (void)RCC_AHB1ENR;
    for (uint32_t i = 0; i < LED_COUNT; ++i) {
        Pin p = leds[i];
        uint32_t shift = 2u * p.pin;
        led_write(i, false); /* начальное состояние до настройки выхода */
        GPIO_OTYPER(p.port) &= ~(1u << p.pin);
        GPIO_OSPEEDR(p.port) &= ~(3u << shift);
        GPIO_PUPDR(p.port) &= ~(3u << shift);
        GPIO_MODER(p.port) = (GPIO_MODER(p.port) & ~(3u << shift)) | (1u << shift);
    }
    for (uint32_t i = 0; i < BUTTON_COUNT; ++i) {
        Pin p = buttons[i];
        uint32_t shift = 2u * p.pin;
        GPIO_MODER(p.port) &= ~(3u << shift);
        GPIO_PUPDR(p.port) = (GPIO_PUPDR(p.port) & ~(3u << shift)) |
                              ((BUTTON_ACTIVE_LOW ? 1u : 2u) << shift);
    }
    RCC_APB1ENR |= 3u;
    (void)RCC_APB1ENR;
    RCC_APB1RSTR |= 3u;
    RCC_APB1RSTR &= ~3u;
    timer_init(TIM2);
    timer_init(TIM3);
}

void timers_start(void)
{
    /* Equal interrupt priorities: TIM2 and TIM3 cannot preempt one another. */
    (*(volatile uint8_t *)(uintptr_t)(0xE000E400u + TIM2_IRQ)) = 0u;
    (*(volatile uint8_t *)(uintptr_t)(0xE000E400u + TIM3_IRQ)) = 0u;
    NVIC_ICPR0 = (1u << TIM2_IRQ) | (1u << TIM3_IRQ);
    NVIC_ISER0 = (1u << TIM2_IRQ) | (1u << TIM3_IRQ);
    TIM_CR1(TIM2) |= 1u;
    TIM_CR1(TIM3) |= 1u;
}

/* Read and acknowledge the hardware update interrupt. */
bool timer2_take_update(void)
{
    if (!(TIM_SR(TIM2) & 1u)) return false;
    TIM_SR(TIM2) = 0u;
    return true;
}

bool timer3_take_update(void)
{
    if (!(TIM_SR(TIM3) & 1u)) return false;
    TIM_SR(TIM3) = 0u;
    return true;
}
