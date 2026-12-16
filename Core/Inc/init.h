#ifndef INIT_H
#define INIT_H
#include "stm32f429xx.h"
#include <stdbool.h>

// PC0: собственные адреса регистров и макрос настройки выхода
#define REG32(addr) (*(volatile uint32_t *)(addr))
#define MY_C_MODER REG32(0x40020800UL)
#define MY_C_BSRR  REG32(0x40020818UL)
#define MY_OUTPUT(reg, n) do { \
    (reg) = ((reg) & ~(3UL << (2U*(n)))) | (1UL << (2U*(n))); \
} while (0)
void hardware_init(void);
void led_write(unsigned index, bool on);
#endif
