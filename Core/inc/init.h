#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"
#include "stm32f429xx.h"
#include <stdint.h>

#define RCC_AHB1ENR             *(uint32_t *)(0x40023800UL + 0x30UL)
#define RCC_AHB1ENR_GPIOCEN     0x04UL
#define RCC_AHB1ENR_GPIODEN     0x08UL
#define RCC_AHB1ENR_GPIOEEN     0x10UL

//Регистры порта С (кнопки)
#define GPIOC_MODER             *(uint32_t *)(0x40020800UL + 0x00UL)
#define GPIOC_PUPDR             *(uint32_t *)(0x40020800UL + 0x0CUL)
#define GPIOC_IDR               *(uint32_t *)(0x40020800UL + 0x10UL)

//Регистры порта D (светодиоды: PD12, PD13, PD14, PD15)
#define GPIOD_MODER             *(uint32_t *)(0x40020C00UL + 0x00UL)
#define GPIOD_OTYPER            *(uint32_t *)(0x40020C00UL + 0x04UL)
#define GPIOD_OSPEEDR           *(uint32_t *)(0x40020C00UL + 0x08UL)
#define GPIOD_PUPDR             *(uint32_t *)(0x40020C00UL + 0x0CUL)
#define GPIOD_BSRR              *(uint32_t *)(0x40020C00UL + 0x18UL)

//Регистры порта E (светодиоды: PE10, PE11)
#define GPIOE_MODER             *(uint32_t *)(0x40021000UL + 0x00UL)
#define GPIOE_OTYPER            *(uint32_t *)(0x40021000UL + 0x04UL)
#define GPIOE_OSPEEDR           *(uint32_t *)(0x40021000UL + 0x08UL)
#define GPIOE_PUPDR             *(uint32_t *)(0x40021000UL + 0x0CUL)
#define GPIOE_BSRR              *(uint32_t *)(0x40021000UL + 0x18UL)

// Настройка светодиодов как выходов
#define GPIO_MODER_OUT12        0x01000000UL
#define GPIO_MODER_OUT13        0x04000000UL
#define GPIO_MODER_OUT14        0x10000000UL
#define GPIO_MODER_OUT15        0x40000000UL

#define GPIO_MODER_OUT10        0x00100000UL
#define GPIO_MODER_OUT11        0x00400000UL

//Включение светодиодов
#define GPIO_BSRR_BS12          0x00001000UL
#define GPIO_BSRR_BS13          0x00002000UL
#define GPIO_BSRR_BS14          0x00004000UL
#define GPIO_BSRR_BS15          0x00008000UL

#define GPIO_BSRR_BS10          0x00000400UL
#define GPIO_BSRR_BS11          0x00000800UL

//Выключение светодиодов
#define GPIO_BSRR_BR12          0x10000000UL
#define GPIO_BSRR_BR13          0x20000000UL
#define GPIO_BSRR_BR14          0x40000000UL
#define GPIO_BSRR_BR15          0x80000000UL

#define GPIO_BSRR_BR10          0x04000000UL
#define GPIO_BSRR_BR11          0x08000000UL

void __GPIO_Config_Memory(void);
void __GPIO_Config_Def(void);
void __GPIO_Config_CMSIS(void);

#define BIT_SET(REG, VAL)   ((REG) |= (VAL))
#define BIT_CLEAR(REG, VAL) ((REG) &= ~(VAL))
#define REG_WRITE(REG, VAL) ((REG) = (VAL))
#define BIT_READ(REG, VAL)  ((REG) & (VAL))

#endif