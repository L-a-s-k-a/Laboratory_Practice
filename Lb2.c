#include "stm32f4xx.h"  
#include <stdint.h>

#define LED_COUNT          6u
#define DEBOUNCE_MS        25u
#define HOLD_FREQ_MS       2000u   
#define HOLD_MODE_MS       4000u   
#define SYSTICK_RELOAD_1MS 179999u 

static const uint8_t led_pins[LED_COUNT] = {9u, 11u, 13u, 10u, 12u, 14u};
static const uint32_t half_period_ms[3] = {1250u, 455u, 263u}; 
static const float freq_hz_table[3] = {0.4f, 1.1f, 1.9f};

static volatile uint32_t ms_ticks = 0u;


volatile uint8_t step = 0u;         
volatile uint8_t blink_mode = 0u;    
volatile uint8_t freq_idx = 0u;     
volatile float current_freq_hz = 0.4f;
volatile uint8_t blink_on = 1u;

void SysTick_Handler(void)
{
    ms_ticks++;
}

static void systick_init_1ms(void)
{
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk,
               SYSTICK_RELOAD_1MS << SysTick_LOAD_RELOAD_Pos);
    MODIFY_REG(SysTick->VAL, SysTick_VAL_CURRENT_Msk, 0u);
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
}

static uint32_t millis(void)
{
    return ms_ticks;
}

static void delay_ms(uint32_t wait_ms)
{
    uint32_t start = millis();
    while ((millis() - start) < wait_ms) {
        __NOP();
    }
}

static void GPIO_Init(void)
{
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN);

    for (uint8_t i = 0u; i < LED_COUNT; i++) {
        uint8_t pin = led_pins[i];
        MODIFY_REG(GPIOE->MODER, (3UL << (pin * 2u)), (1UL << (pin * 2u)));
        CLEAR_BIT(GPIOE->OTYPER, (1UL << pin));
    }

    /* PF13: вход с подтяжкой к VDD (нажатие даёт 0) */
    MODIFY_REG(GPIOF->MODER, (3UL << (13u * 2u)), 0u);
    MODIFY_REG(GPIOF->PUPDR, (3UL << (13u * 2u)), (1UL << (13u * 2u)));
}

static void leds_off(void)
{
    uint32_t mask = 0u;
    for (uint8_t i = 0u; i < LED_COUNT; i++) {
        mask |= (1UL << (led_pins[i] + 16u));
    }
    GPIOE->BSRR = mask;
}

static void leds_all_on(void)
{
    uint32_t mask = 0u;
    for (uint8_t i = 0u; i < LED_COUNT; i++) {
        mask |= (1UL << led_pins[i]);
    }
    GPIOE->BSRR = mask;
}

static void apply_steady_state(void)
{
    if (step == 0u) {
        leds_off();
    } else if (step <= LED_COUNT) {
        leds_off();
        GPIOE->BSRR = (1UL << led_pins[step - 1u]);
    } else {
        leds_all_on();
    }
}

static void update_blink(uint32_t *last_toggle_ms)
{
    uint32_t now = millis();
    if (!blink_mode || (step == 0u)) {
        return;
    }
    if ((now - *last_toggle_ms) < half_period_ms[freq_idx]) {
        return;
    }

    *last_toggle_ms = now;
    if (blink_on == 0u) {
        apply_steady_state();
        blink_on = 1u;
    } else {
        leds_off();
        blink_on = 0u;
    }
}

static uint8_t button_pressed(void)
{
    return (READ_BIT(GPIOF->IDR, (1UL << 13u)) == 0u) ? 1u : 0u;
}

static void handle_button_action(uint32_t held_ms, uint32_t *last_toggle_ms)
{
    if (held_ms >= HOLD_MODE_MS) {
        blink_mode = (blink_mode == 0u) ? 1u : 0u;
        blink_on = 1u;
        *last_toggle_ms = millis();
        apply_steady_state();
    } else if (held_ms >= HOLD_FREQ_MS) {
        if (blink_mode) {
            freq_idx = (uint8_t)((freq_idx + 1u) % 3u);
            current_freq_hz = freq_hz_table[freq_idx];
            *last_toggle_ms = millis();
        }
    } else {
        step++;
        if (step > (LED_COUNT + 1u)) {
            step = 0u;
        }
        blink_on = 1u;
        *last_toggle_ms = millis();
        apply_steady_state();
    }
}

int main(void)
{
    uint32_t last_toggle_ms = 0u;

    systick_init_1ms();
    GPIO_Init();
    leds_off();

    while (1) {
        if (button_pressed()) {
            delay_ms(DEBOUNCE_MS);
            if (button_pressed()) {
                uint32_t press_start = millis();

                while (button_pressed()) {
                    update_blink(&last_toggle_ms);
                }

                uint32_t held_ms = millis() - press_start;
                delay_ms(DEBOUNCE_MS);
                handle_button_action(held_ms, &last_toggle_ms);
            }
        }

        update_blink(&last_toggle_ms);
    }
}
//////////*макросы*/
#include <stdint.h>


#define PERIPH_BASE_ADDR       0x40000000UL
#define AHB1_BASE_ADDR         (PERIPH_BASE_ADDR + 0x00020000UL)
#define GPIOE_BASE_ADDR        (AHB1_BASE_ADDR + 0x1000UL)
#define GPIOF_BASE_ADDR        (AHB1_BASE_ADDR + 0x1400UL)
#define RCC_BASE_ADDR          (AHB1_BASE_ADDR + 0x3800UL)
#define SYSTICK_BASE_ADDR      0xE000E010UL

/* Регистры */
#define RCC_AHB1ENR            (*(volatile uint32_t *)(RCC_BASE_ADDR + 0x30UL))
#define GPIOE_MODER            (*(volatile uint32_t *)(GPIOE_BASE_ADDR + 0x00UL))
#define GPIOE_OTYPER           (*(volatile uint32_t *)(GPIOE_BASE_ADDR + 0x04UL))
#define GPIOE_BSRR             (*(volatile uint32_t *)(GPIOE_BASE_ADDR + 0x18UL))

#define GPIOF_MODER            (*(volatile uint32_t *)(GPIOF_BASE_ADDR + 0x00UL))
#define GPIOF_PUPDR            (*(volatile uint32_t *)(GPIOF_BASE_ADDR + 0x0CUL))
#define GPIOF_IDR              (*(volatile uint32_t *)(GPIOF_BASE_ADDR + 0x10UL))

#define STK_CTRL               (*(volatile uint32_t *)(SYSTICK_BASE_ADDR + 0x00UL))
#define STK_LOAD               (*(volatile uint32_t *)(SYSTICK_BASE_ADDR + 0x04UL))
#define STK_VAL                (*(volatile uint32_t *)(SYSTICK_BASE_ADDR + 0x08UL))


#define SET_BIT(REG, BIT)          ((REG) |= (BIT))
#define CLEAR_BIT(REG, BIT)        ((REG) &= ~(BIT))
#define READ_BIT(REG, BIT)         ((REG) & (BIT))
#define MODIFY_REG(REG, MSK, VAL)  ((REG) = (((REG) & ~(MSK)) | (VAL)))


#define RCC_AHB1ENR_GPIOEEN      (1UL << 4)
#define RCC_AHB1ENR_GPIOFEN      (1UL << 5)

#define STK_CTRL_ENABLE          (1UL << 0)
#define STK_CTRL_TICKINT         (1UL << 1)
#define STK_CTRL_CLKSOURCE       (1UL << 2)
#define STK_LOAD_RELOAD_MSK      0x00FFFFFFUL
#define STK_VAL_CURRENT_MSK      0x00FFFFFFUL

#define LED_COUNT                6u
#define DEBOUNCE_MS              25u
#define HOLD_FREQ_MS             2000u
#define HOLD_MODE_MS             4000u
#define SYSTICK_RELOAD_1MS       179999u

static const uint8_t led_pins[LED_COUNT] = {9u, 11u, 13u, 10u, 12u, 14u};
static const uint32_t half_period_ms[3] = {1250u, 455u, 263u};
static const float freq_hz_table[3] = {0.4f, 1.1f, 1.9f};

static volatile uint32_t ms_ticks = 0u;

volatile uint8_t step = 0u;
volatile uint8_t blink_mode = 0u;
volatile uint8_t freq_idx = 0u;
volatile float current_freq_hz = 0.4f;
volatile uint8_t blink_on = 1u;

void SysTick_Handler(void)
{
    ms_ticks++;
}

static void systick_init_1ms(void)
{
    CLEAR_BIT(STK_CTRL, STK_CTRL_ENABLE);
    SET_BIT(STK_CTRL, STK_CTRL_TICKINT);
    SET_BIT(STK_CTRL, STK_CTRL_CLKSOURCE);
    MODIFY_REG(STK_LOAD, STK_LOAD_RELOAD_MSK, SYSTICK_RELOAD_1MS);
    MODIFY_REG(STK_VAL, STK_VAL_CURRENT_MSK, 0u);
    SET_BIT(STK_CTRL, STK_CTRL_ENABLE);
}

static uint32_t millis(void)
{
    return ms_ticks;
}

static void delay_ms(uint32_t wait_ms)
{
    uint32_t start = millis();
    while ((millis() - start) < wait_ms) {
        __asm volatile ("nop");
    }
}

static void GPIO_Init(void)
{
    SET_BIT(RCC_AHB1ENR, RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN);

    for (uint8_t i = 0u; i < LED_COUNT; i++) {
        uint8_t pin = led_pins[i];
        MODIFY_REG(GPIOE_MODER, (3UL << (pin * 2u)), (1UL << (pin * 2u)));
        CLEAR_BIT(GPIOE_OTYPER, (1UL << pin));
    }

    MODIFY_REG(GPIOF_MODER, (3UL << (13u * 2u)), 0u);
    MODIFY_REG(GPIOF_PUPDR, (3UL << (13u * 2u)), (1UL << (13u * 2u)));
}

static void leds_off(void)
{
    uint32_t mask = 0u;
    for (uint8_t i = 0u; i < LED_COUNT; i++) {
        mask |= (1UL << (led_pins[i] + 16u));
    }
    GPIOE_BSRR = mask;
}

static void leds_all_on(void)
{
    uint32_t mask = 0u;
    for (uint8_t i = 0u; i < LED_COUNT; i++) {
        mask |= (1UL << led_pins[i]);
    }
    GPIOE_BSRR = mask;
}

static void apply_steady_state(void)
{
    if (step == 0u) {
        leds_off();
    } else if (step <= LED_COUNT) {
        leds_off();
        GPIOE_BSRR = (1UL << led_pins[step - 1u]);
    } else {
        leds_all_on();
    }
}

static void update_blink(uint32_t *last_toggle_ms)
{
    uint32_t now = millis();
    if (!blink_mode || (step == 0u)) {
        return;
    }
    if ((now - *last_toggle_ms) < half_period_ms[freq_idx]) {
        return;
    }

    *last_toggle_ms = now;
    if (blink_on == 0u) {
        apply_steady_state();
        blink_on = 1u;
    } else {
        leds_off();
        blink_on = 0u;
    }
}

static uint8_t button_pressed(void)
{
    return (READ_BIT(GPIOF_IDR, (1UL << 13u)) == 0u) ? 1u : 0u;
}

static void handle_button_action(uint32_t held_ms, uint32_t *last_toggle_ms)
{
    if (held_ms >= HOLD_MODE_MS) {
        blink_mode = (blink_mode == 0u) ? 1u : 0u;
        blink_on = 1u;
        *last_toggle_ms = millis();
        apply_steady_state();
    } else if (held_ms >= HOLD_FREQ_MS) {
        if (blink_mode) {
            freq_idx = (uint8_t)((freq_idx + 1u) % 3u);
            current_freq_hz = freq_hz_table[freq_idx];
            *last_toggle_ms = millis();
        }
    } else {
        step++;
        if (step > (LED_COUNT + 1u)) {
            step = 0u;
        }
        blink_on = 1u;
        *last_toggle_ms = millis();
        apply_steady_state();
    }
}

int main(void)
{
    uint32_t last_toggle_ms = 0u;

    systick_init_1ms();
    GPIO_Init();
    leds_off();

    while (1) {
        if (button_pressed()) {
            delay_ms(DEBOUNCE_MS);
            if (button_pressed()) {
                uint32_t press_start = millis();

                while (button_pressed()) {
                    update_blink(&last_toggle_ms);
                }

                uint32_t held_ms = millis() - press_start;
                delay_ms(DEBOUNCE_MS);
                handle_button_action(held_ms, &last_toggle_ms);
            }
        }

        update_blink(&last_toggle_ms);
    }
}
///////////указатели
#include <stdint.h>

static const uint8_t led_pins[6] = {9u, 11u, 13u, 10u, 12u, 14u};
static const uint32_t half_period_ms[3] = {1250u, 455u, 263u};
static const float freq_hz_table[3] = {0.4f, 1.1f, 1.9f};

static volatile uint32_t ms_ticks = 0u;

volatile uint8_t step = 0u;
volatile uint8_t blink_mode = 0u;
volatile uint8_t freq_idx = 0u;
volatile float current_freq_hz = 0.4f;
volatile uint8_t blink_on = 1u;

void SysTick_Handler(void)
{
    ms_ticks++;
}

static void systick_init_1ms(void)
{
    volatile uint32_t *stk_ctrl = (volatile uint32_t *)0xE000E010UL;
    volatile uint32_t *stk_load = (volatile uint32_t *)0xE000E014UL;
    volatile uint32_t *stk_val  = (volatile uint32_t *)0xE000E018UL;

    *stk_ctrl &= ~(1UL << 0);            /* ENABLE = 0 */
    *stk_ctrl |=  (1UL << 1);            /* TICKINT = 1 */
    *stk_ctrl |=  (1UL << 2);            /* CLKSOURCE = AHB */
    *stk_load = 179999u;                 /* 1 мс при 180 МГц */
    *stk_val  = 0u;
    *stk_ctrl |=  (1UL << 0);            /* ENABLE = 1 */
}

static uint32_t millis(void)
{
    return ms_ticks;
}

static void delay_ms(uint32_t wait_ms)
{
    uint32_t start = millis();
    while ((millis() - start) < wait_ms) {
        __asm volatile ("nop");
    }
}

static void GPIO_Init(void)
{
    volatile uint32_t *rcc_ahb1enr = (volatile uint32_t *)0x40023830UL;
    volatile uint32_t *gpioe_moder = (volatile uint32_t *)0x40021000UL;
    volatile uint32_t *gpioe_otyper= (volatile uint32_t *)0x40021004UL;
    volatile uint32_t *gpiod_f_mod = (volatile uint32_t *)0x40021400UL;
    volatile uint32_t *gpiod_f_pupd= (volatile uint32_t *)0x4002140CUL;

    *rcc_ahb1enr |= (1UL << 4) | (1UL << 5); /* GPIOE и GPIOF */

    for (uint8_t i = 0u; i < 6u; i++) {
        uint8_t pin = led_pins[i];
        *gpioe_moder &= ~(3UL << (pin * 2u));
        *gpioe_moder |=  (1UL << (pin * 2u));
        *gpioe_otyper &= ~(1UL << pin);
    }

    *gpiod_f_mod &= ~(3UL << (13u * 2u));
    *gpiod_f_pupd &= ~(3UL << (13u * 2u));
    *gpiod_f_pupd |=  (1UL << (13u * 2u)); /* Pull-up */
}

static void leds_off(void)
{
    volatile uint32_t *gpioe_bsrr = (volatile uint32_t *)0x40021018UL;
    uint32_t mask = 0u;
    for (uint8_t i = 0u; i < 6u; i++) {
        mask |= (1UL << (led_pins[i] + 16u));
    }
    *gpioe_bsrr = mask;
}

static void leds_all_on(void)
{
    volatile uint32_t *gpioe_bsrr = (volatile uint32_t *)0x40021018UL;
    uint32_t mask = 0u;
    for (uint8_t i = 0u; i < 6u; i++) {
        mask |= (1UL << led_pins[i]);
    }
    *gpioe_bsrr = mask;
}

static void apply_steady_state(void)
{
    volatile uint32_t *gpioe_bsrr = (volatile uint32_t *)0x40021018UL;
    if (step == 0u) {
        leds_off();
    } else if (step <= 6u) {
        leds_off();
        *gpioe_bsrr = (1UL << led_pins[step - 1u]);
    } else {
        leds_all_on();
    }
}

static void update_blink(uint32_t *last_toggle_ms)
{
    uint32_t now = millis();
    if (!blink_mode || (step == 0u)) {
        return;
    }
    if ((now - *last_toggle_ms) < half_period_ms[freq_idx]) {
        return;
    }

    *last_toggle_ms = now;
    if (blink_on == 0u) {
        apply_steady_state();
        blink_on = 1u;
    } else {
        leds_off();
        blink_on = 0u;
    }
}

static uint8_t button_pressed(void)
{
    volatile uint32_t *gpiod_f_idr = (volatile uint32_t *)0x40021410UL;
    return (((*gpiod_f_idr) & (1UL << 13u)) == 0u) ? 1u : 0u;
}

static void handle_button_action(uint32_t held_ms, uint32_t *last_toggle_ms)
{
    if (held_ms >= 4000u) {
        blink_mode = (blink_mode == 0u) ? 1u : 0u;
        blink_on = 1u;
        *last_toggle_ms = millis();
        apply_steady_state();
    } else if (held_ms >= 2000u) {
        if (blink_mode) {
            freq_idx = (uint8_t)((freq_idx + 1u) % 3u);
            current_freq_hz = freq_hz_table[freq_idx];
            *last_toggle_ms = millis();
        }
    } else {
        step++;
        if (step > 7u) {
            step = 0u;
        }
        blink_on = 1u;
        *last_toggle_ms = millis();
        apply_steady_state();
    }
}

int main(void)
{
    uint32_t last_toggle_ms = 0u;

    systick_init_1ms();
    GPIO_Init();
    leds_off();

    while (1) {
        if (button_pressed()) {
            delay_ms(25u);
            if (button_pressed()) {
                uint32_t press_start = millis();

                while (button_pressed()) {
                    update_blink(&last_toggle_ms);
                }

                uint32_t held_ms = millis() - press_start;
                delay_ms(25u);
                handle_button_action(held_ms, &last_toggle_ms);
            }
        }

        update_blink(&last_toggle_ms);
    }
}