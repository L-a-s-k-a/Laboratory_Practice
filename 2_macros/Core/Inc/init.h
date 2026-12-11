#ifndef INIT_H
#define INIT_H

#include <stdint.h>      /* даёт типы uint8_t (число 0..255), uint32_t и т.п. */

/* ---------- Адреса: где в памяти лежит начало каждого блока ---------- */
#define MY_RCC_BASE     0x40023800UL     /* RCC - управление тактированием (питанием портов) */
#define MY_GPIOB_BASE   0x40020400UL     /* порт B */
#define MY_GPIOC_BASE   0x40020800UL     /* порт C */
#define MY_GPIOF_BASE   0x40021400UL     /* порт F */

#define REG32(addr)     (*(volatile uint32_t*)(addr))

/* ---------- Регистры: адрес блока + смещение внутри блока ---------- */
#define RCC_AHB1ENR     REG32(MY_RCC_BASE   + 0x30UL)   /* включение питания портов */

#define GPIOB_MODER     REG32(MY_GPIOB_BASE + 0x00UL)   /* режим ножек порта B (вход/выход) */
#define GPIOB_OTYPER    REG32(MY_GPIOB_BASE + 0x04UL)   /* тип выхода порта B               */
#define GPIOB_BSRR      REG32(MY_GPIOB_BASE + 0x18UL)   /* включить/выключить ножки порта B */

#define GPIOC_IDR       REG32(MY_GPIOC_BASE + 0x10UL)   /* что сейчас на ножках порта C     */

#define GPIOF_MODER     REG32(MY_GPIOF_BASE + 0x00UL)   /* режим ножек порта F              */
#define GPIOF_OTYPER    REG32(MY_GPIOF_BASE + 0x04UL)   /* тип выхода порта F               */
#define GPIOF_PUPDR     REG32(MY_GPIOF_BASE + 0x0CUL)   /* подтяжка ножек порта F           */
#define GPIOF_IDR       REG32(MY_GPIOF_BASE + 0x10UL)   /* что сейчас на ножках порта F     */
#define GPIOF_BSRR      REG32(MY_GPIOF_BASE + 0x18UL)   /* включить/выключить ножки порта F */

/* ---------- Биты включения питания портов ---------- */
#define RCC_GPIOBEN     (1UL << 1)       /* порт B - бит 1 */
#define RCC_GPIOCEN     (1UL << 2)       /* порт C - бит 2 */
#define RCC_GPIOFEN     (1UL << 5)       /* порт F - бит 5 */

#define SET_BIT(REG, BIT)     ((REG) |= (BIT))
#define CLEAR_BIT(REG, BIT)   ((REG) &= ~(BIT))
#define READ_BIT(REG, BIT)    ((REG) & (BIT))

#define MODE_MASK(pin)   (3UL << ((pin) * 2))
#define MODE_OUT(pin)    (1UL << ((pin) * 2))
#define PUPD_DOWN(pin)   (2UL << ((pin) * 2))
#define PIN_BIT(pin)     (1UL << (pin))

#define BSRR_ON(pin)     (1UL << (pin))
#define BSRR_OFF(pin)    (1UL << ((pin) + 16))

/* ---------- Номера ножек (ИМЯ -> номер) ---------- */
#define LED1_PIN   0     /* порт B */
#define LED2_PIN   7     /* порт B */
#define LED3_PIN   14    /* порт B */
#define LED4_PIN   12    /* порт F */
#define LED5_PIN   13    /* порт F */
#define LED6_PIN   14    /* порт F */
#define BTN1_PIN   13    /* порт C */
#define BTN2_PIN   15    /* порт F */

#define LED_COUNT  6     /* всего светодиодов */

/* ---------- Функции (их описание - в init.c) ---------- */
void    GPIO_Ini(void);                      /* настроить ножки - вызываем один раз в начале */
uint8_t Btn1_Pressed(void);                  /* кнопка 1 нажата? возвращает 1 (да) или 0 (нет) */
uint8_t Btn2_Pressed(void);                  /* кнопка 2 нажата? возвращает 1 (да) или 0 (нет) */
void    LED_Set(uint8_t num, uint8_t state); /* светодиод номер num (1..6): state 1 - включить, 0 - выключить */
void    LEDs_Show(uint8_t count);            /* включить первые count светодиодов, остальные выключить */
void    delay_ms(uint32_t ms);               /* подождать примерно ms миллисекунд */

#endif
