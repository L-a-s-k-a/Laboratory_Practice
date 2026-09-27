#ifndef INIT_H
#define INIT_H

#include <stdint.h>

/* ---------- RCC: тактирование GPIO ---------- */
#define RCC_AHB1ENR             (*(volatile uint32_t*)(0x40023800UL + 0x30UL))
#define RCC_GPIOB_EN            0x02UL      /* бит 1 */
#define RCC_GPIOC_EN            0x04UL      /* бит 2 */
#define RCC_GPIOF_EN            0x20UL      /* бит 5 */

/* ---------- GPIOC: кнопка 1 (PC13, user button на плате) ---------- */
#define GPIOC_IDR               (*(volatile uint32_t*)(0x40020800UL + 0x10UL))
#define GPIOC_IDR_PIN13         0x2000UL

/* ---------- GPIOF: светодиоды 4..6 (PF12, PF13, PF14) и кнопка 2 (PF15) ---------- */
#define GPIOF_MODER             (*(volatile uint32_t*)(0x40021400UL + 0x00UL))
#define GPIOF_OTYPER            (*(volatile uint32_t*)(0x40021400UL + 0x04UL))
#define GPIOF_OSPEEDR           (*(volatile uint32_t*)(0x40021400UL + 0x08UL))
#define GPIOF_PUPDR             (*(volatile uint32_t*)(0x40021400UL + 0x0CUL))
#define GPIOF_IDR               (*(volatile uint32_t*)(0x40021400UL + 0x10UL))
#define GPIOF_BSRR              (*(volatile uint32_t*)(0x40021400UL + 0x18UL))

#define GPIOF_MODE_PIN12_OUT    (0x1UL << 24)
#define GPIOF_MODE_PIN13_OUT    (0x1UL << 26)
#define GPIOF_MODE_PIN14_OUT    (0x1UL << 28)
#define GPIOF_PUPDR_PIN15_PD    (0x1UL << 30)   /* 01 - Pull-up */
#define GPIOF_IDR_PIN15         0x8000UL

#define GPIOF_BSRR_PIN12_SET    (1UL << 12)
#define GPIOF_BSRR_PIN13_SET    (1UL << 13)
#define GPIOF_BSRR_PIN14_SET    (1UL << 14)
#define GPIOF_BSRR_PIN12_RESET  (1UL << (12 + 16))
#define GPIOF_BSRR_PIN13_RESET  (1UL << (13 + 16))
#define GPIOF_BSRR_PIN14_RESET  (1UL << (14 + 16))

/* ---------- Макросы ---------- */
#define SET_BIT(REG, BIT)       ((REG) |= (BIT))
#define READ_BIT(REG, BIT)      ((REG) & (BIT))

/* ---------- Кнопки (активный уровень = 1) ---------- */
#define BTN1_PRESSED()          (READ_BIT(GPIOC_IDR, GPIOC_IDR_PIN13) != 0)
#define BTN2_PRESSED()          (READ_BIT(GPIOF_IDR, GPIOF_IDR_PIN15) == 0)

#define LED_COUNT               6

void GPIO_Ini(void);
void LED_Set(uint8_t num, uint8_t state);   /* num = 1..6 */
void LEDs_Show(uint8_t count);              /* включить первые count светодиодов */
void delay_ms(uint32_t ms);

#endif
