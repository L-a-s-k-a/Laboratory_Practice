#ifndef INIT_H
#define INIT_H

#include <stdint.h>
#include <stdbool.h>

void GPIO_Ini(void);
void Poll(bool *flag);
void Step(uint8_t *count, bool *flag);

#endif

/*
#ifndef INIT_H
#define INIT_H

#include <stdint.h>
#include <stdbool.h>

#define CLOCK_AHB1_ENABLE_REG        (*(uint32_t*)(0x40023800UL + 0x30UL))

#define LED_D15_PORT_MODE_REG        (*(uint32_t*)(0x40020C00UL + 0x00UL))
#define LED_D15_PORT_TYPE_REG        (*(uint32_t*)(0x40020C00UL + 0x04UL))
#define LED_D15_PORT_SPEED_REG       (*(uint32_t*)(0x40020C00UL + 0x08UL))
#define LED_D15_PORT_PULL_REG        (*(uint32_t*)(0x40020C00UL + 0x0CUL))
#define LED_D15_PORT_INPUT_REG       (*(uint32_t*)(0x40020C00UL + 0x10UL))
#define LED_D15_PORT_SET_RESET_REG   (*(uint32_t*)(0x40020C00UL + 0x18UL))

#define LED_F12_F13_PORT_MODE_REG    (*(uint32_t*)(0x40021400UL + 0x00UL))
#define LED_F12_F13_PORT_TYPE_REG    (*(uint32_t*)(0x40021400UL + 0x04UL))
#define LED_F12_F13_PORT_SPEED_REG   (*(uint32_t*)(0x40021400UL + 0x08UL))
#define LED_F12_F13_PORT_PULL_REG    (*(uint32_t*)(0x40021400UL + 0x0CUL))
#define BTN_F14_PORT_INPUT_REG       (*(uint32_t*)(0x40021400UL + 0x10UL))
#define LED_F12_F13_PORT_SET_RST_REG (*(uint32_t*)(0x40021400UL + 0x18UL))

#define ENABLE_PORTS_DEF_CLOCK       0x38UL

#define LED_D15_MODE_MASK            0xC0000000UL
#define LED_D15_OUTPUT_MODE          0x40000000UL
#define LED_D15_TYPE_MASK            0xC000UL
#define LED_D15_PUSH_PULL_MODE       0x4000UL
#define LED_D15_SPEED_MASK           0xC0000000UL
#define LED_D15_MEDIUM_SPEED         0x40000000UL
#define LED_D15_PULL_MASK            0xC0000000UL
#define BTN_D14_PIN_MASK             0x4000UL
#define LED_D15_TURN_ON              0x00008000UL
#define LED_D15_TURN_OFF             0x80000000UL

#define LED_F12_F13_MODE_MASK        0x0F000000UL
#define LED_F12_F13_OUTPUT_MODE      0x05000000UL
#define LED_F12_F13_TYPE_MASK        0x3000UL
#define LED_F12_F13_SPEED_MASK       0x0F000000UL
#define LED_F12_F13_MEDIUM_SPEED     0x05000000UL
#define LED_F12_F13_PULL_MASK        0x0F000000UL
#define BTN_F14_PIN_MASK             0x4000UL

#define LED_F13_TURN_ON              0x00002000UL
#define LED_F13_TURN_OFF             0x20000000UL
#define LED_F12_TURN_ON              0x00001000UL
#define LED_F12_TURN_OFF             0x10000000UL

#define DEBOUNCE_DELAY_CYCLES        1000000UL

#define SET_BITS(REG, MASK)          ((REG) |= (MASK))
#define CLEAR_BITS(REG, MASK)        ((REG) &= ~(MASK))
#define IS_BIT_SET(REG, MASK)        (((REG) & (MASK)) != 0U)

void GPIO_Ini(void);
void Poll(bool *flag);
void Step(uint8_t *count, bool *flag);

#endif
*/




/*
#ifndef INIT_H
#define INIT_H

#ifndef STM32F429xx
#define STM32F429xx
#endif

#include <stdint.h>
#include <stdbool.h>
#include "stm32f4xx.h"

#ifndef GPIO_MODER_MODE15_Msk
#define GPIO_MODER_MODE15_Msk      (0x3UL << (15U * 2U))
#endif
#ifndef GPIO_MODER_MODE15_0
#define GPIO_MODER_MODE15_0        (0x1UL << (15U * 2U))
#endif
#ifndef GPIO_MODER_MODE12_Msk
#define GPIO_MODER_MODE12_Msk      (0x3UL << (12U * 2U))
#endif
#ifndef GPIO_MODER_MODE12_0
#define GPIO_MODER_MODE12_0        (0x1UL << (12U * 2U))
#endif
#ifndef GPIO_MODER_MODE13_Msk
#define GPIO_MODER_MODE13_Msk      (0x3UL << (13U * 2U))
#endif
#ifndef GPIO_MODER_MODE13_0
#define GPIO_MODER_MODE13_0        (0x1UL << (13U * 2U))
#endif
#ifndef GPIO_OTYPER_OT15
#define GPIO_OTYPER_OT15           (0x1UL << 15U)
#endif
#ifndef GPIO_OTYPER_OT14
#define GPIO_OTYPER_OT14           (0x1UL << 14U)
#endif
#ifndef GPIO_OTYPER_OT13
#define GPIO_OTYPER_OT13           (0x1UL << 13U)
#endif
#ifndef GPIO_OTYPER_OT12
#define GPIO_OTYPER_OT12           (0x1UL << 12U)
#endif
#ifndef GPIO_OSPEEDER_OSPEEDR15_Msk
#define GPIO_OSPEEDER_OSPEEDR15_Msk (0x3UL << (15U * 2U))
#endif
#ifndef GPIO_OSPEEDER_OSPEEDR15_0
#define GPIO_OSPEEDER_OSPEEDR15_0  (0x1UL << (15U * 2U))
#endif
#ifndef GPIO_OSPEEDER_OSPEEDR12_Msk
#define GPIO_OSPEEDER_OSPEEDR12_Msk (0x3UL << (12U * 2U))
#endif
#ifndef GPIO_OSPEEDER_OSPEEDR12_0
#define GPIO_OSPEEDER_OSPEEDR12_0  (0x1UL << (12U * 2U))
#endif
#ifndef GPIO_OSPEEDER_OSPEEDR13_Msk
#define GPIO_OSPEEDER_OSPEEDR13_Msk (0x3UL << (13U * 2U))
#endif
#ifndef GPIO_OSPEEDER_OSPEEDR13_0
#define GPIO_OSPEEDER_OSPEEDR13_0  (0x1UL << (13U * 2U))
#endif
#ifndef GPIO_PUPDR_PUPDR15_Msk
#define GPIO_PUPDR_PUPDR15_Msk     (0x3UL << (15U * 2U))
#endif
#ifndef GPIO_PUPDR_PUPDR12_Msk
#define GPIO_PUPDR_PUPDR12_Msk     (0x3UL << (12U * 2U))
#endif
#ifndef GPIO_PUPDR_PUPDR13_Msk
#define GPIO_PUPDR_PUPDR13_Msk     (0x3UL << (13U * 2U))
#endif
#ifndef GPIO_IDR_ID14
#define GPIO_IDR_ID14              (0x1UL << 14U)
#endif
#ifndef GPIO_BSRR_BS15
#define GPIO_BSRR_BS15             (0x1UL << 15U)
#endif
#ifndef GPIO_BSRR_BR15
#define GPIO_BSRR_BR15             (0x1UL << (15U + 16U))
#endif
#ifndef GPIO_BSRR_BS13
#define GPIO_BSRR_BS13             (0x1UL << 13U)
#endif
#ifndef GPIO_BSRR_BR13
#define GPIO_BSRR_BR13             (0x1UL << (13U + 16U))
#endif
#ifndef GPIO_BSRR_BS12
#define GPIO_BSRR_BS12             (0x1UL << 12U)
#endif
#ifndef GPIO_BSRR_BR12
#define GPIO_BSRR_BR12             (0x1UL << (12U + 16U))
#endif

void GPIO_Ini(void);
void Poll(bool *flag);
void Step(uint8_t *count, bool *flag);

#endif
*/