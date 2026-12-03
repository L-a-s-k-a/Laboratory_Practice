#include "init.h"

// Объявляем глобальные переменные, которые будут использоваться в main.c
extern uint32_t ms_counter; //таймер для кнопки
extern uint32_t last_toggle_time; //таймер для частоты переключения (период)
extern uint8_t short_tap;
extern uint8_t long_tap;

// Переменные для обработки кнопки
uint8_t flag = 0;
// Обработчик системного таймера (тикает 1000 раз в секунду)
void SysTick_Handler(void) {
    //для считывания времени нажатия кнопки
    if (flag){
        ms_counter++;
        if (ms_counter >= 100){
            if (!READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_13)){
                flag = 0;
                if (ms_counter >= 2000){
                    long_tap = 1;
                }
                else{
                    short_tap = 1;
                }
                ms_counter = 0;
            }
        }
    }
    if (READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_13)){
        flag = 1;
    }

    //для переключения светодиодов
    last_toggle_time++;
}

// Обработчик кнопки (PC13)
void EXTI15_10_IRQHandler(void) {
    SET_BIT(EXTI->PR, EXTI_PR_PR13); // Сбрасываем флаг прерывания
}