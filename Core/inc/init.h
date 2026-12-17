#ifndef INIT_H
#define INIT_H

#include "stm32f4xx.h"

enum { LED_COUNT = 6, BUTTON_COUNT = 2 };
enum { BUTTON_1 = 1u << 0, BUTTON_2 = 1u << 1 };

void Board_Init(void);
uint8_t BTN_GetLevels(void);
uint8_t BTN_GetEdges(void);
void LED_Write(uint8_t mask);

#endif