#ifndef __INIT_H
#define __INIT_H

#include "stm32f4xx.h"
#include "stm32f429xx.h"

void GPIOF_PF13_INI(void);
void GPIOE_PE11(void);
void GPIO_Ini(void);

#define MY_RCC_AHB1ENR              *(uint32_t*)(0x40023800UL + 0x30UL)
#define MY_RCC_AHB1ENR_GPIOEEN      0x10UL
#define MY_GPIOE_MODER              *(uint32_t*)(0x40021000UL + 0x00UL)
#define MY_GPIOE_MODER_INP11        ~0xC00000UL
#define MY_GPIOE_PUPDR              *(uint32_t*)(0x40021000UL + 0x0CUL)
#define MY_GPIOE_PUPDR_PU11         0x400000UL
#define MY_GPIOE_PUPDR_PU11_CLEAR   0xC00000UL



#define MY_SET_BIT(REG, BIT)     ((REG) |= (BIT))
#define MY_CLEAR_BIT(REG, BIT)   ((REG) &= ~(BIT))

#endif // __INIT_H