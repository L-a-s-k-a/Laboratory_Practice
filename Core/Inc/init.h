#ifndef INIT_H
#define INIT_H

#include <stdint.h>
#include "stm32f4xx.h"


#ifndef SET_BIT
#define SET_BIT(REG, BIT)     ((REG) |= (BIT))
#endif
#ifndef CLEAR_BIT
#define CLEAR_BIT(REG, BIT)   ((REG) &= ~(BIT))
#endif
#ifndef READ_BIT
#define READ_BIT(REG, BIT)    ((REG) & (BIT))
#endif
#ifndef CLEAR_REG
#define CLEAR_REG(REG)        ((REG) = (0x0))
#endif
#ifndef WRITE_REG
#define WRITE_REG(REG, VAL)   ((REG) = (VAL))
#endif
#ifndef READ_REG
#define READ_REG(REG)         ((REG))
#endif
#ifndef MODIFY_REG
#define MODIFY_REG(REG, CLEARMASK, SETMASK) \
    WRITE_REG((REG), (((READ_REG(REG)) & (~(CLEARMASK))) | (SETMASK)))
#endif


///Собственные директивы для LED2 (синий, PB7)

#define GPIOB_MODER             (*(uint32_t*)(0x40020400UL + 0x00UL))
#define GPIOB_OTYPER            (*(uint32_t*)(0x40020400UL + 0x04UL))
#define GPIOB_OSPEEDR           (*(uint32_t*)(0x40020400UL + 0x08UL))
#define GPIOB_PUPDR             (*(uint32_t*)(0x40020400UL + 0x0CUL))
#define GPIOB_BSRR              (*(uint32_t*)(0x40020400UL + 0x18UL))

#define GPIOB_MODE_PIN7_MASK    0x0000C000UL
#define GPIOB_MODE_PIN7_OUT     0x00004000UL
#define GPIOB_OTYPE_PIN7_MASK   0x00000080UL   ///0 - Push-Pull
#define GPIOB_OSPEED_PIN7_MASK  0x0000C000UL   ///00 - Low speed
#define GPIOB_PUPDR_PIN7_MASK   0x0000C000UL   ///00 - No PU/PD
#define GPIOB_BSRR_PIN7_SET     0x00000080UL
#define GPIOB_BSRR_PIN7_RESET   0x00800000UL

///Номера светодиодов
#define LED_COUNT   3U
#define LED1        0U      ///LD1 зелёный, PB0  - прямое обращение к памяти
#define LED2        1U      ///LD2 синий,   PB7  - собственные директивы
#define LED3        2U      ///LD3 красный, PB14 - библиотека CMSIS

#define LED_ON      1U
#define LED_OFF     0U

void     GPIO_Ini(void);
void     Timer_Ini(void);                  ///запуск таймера SysTick (опрос флага, без прерываний)
uint32_t Millis(void);                     ///время в миллисекундах с момента запуска
void     LED_Set(uint8_t led, uint8_t state);
uint8_t  BTN1_Pressed(void);               ///внешняя кнопка
uint8_t  BTN2_Pressed(void);               ///кнопка USER

#endif ///INIT_H