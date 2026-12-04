#include "it_handlers.h"

extern volatile uint32_t global_tick_count;   // определение в main.c
extern volatile uint8_t led_index;
extern volatile uint8_t freq_index;
extern volatile uint8_t mode_steady;
extern volatile uint8_t hold_state;

volatile uint32_t btn2_press = 0;   // метка нажатия кнопки 2

#define BTN_FILTER_MS 50     // антидребезг

static uint32_t btn1_last = 0, btn2_last = 0;

void SysTick_Handler(void){
    global_tick_count++;
}

/* Кнопка 1 = PB5 следующий светодиод по кругу */
void EXTI9_5_IRQHandler(void){
    if(EXTI->PR & EXTI_PR_PR5){
        EXTI->PR = EXTI_PR_PR5;
        if(global_tick_count - btn1_last >= BTN_FILTER_MS){
            btn1_last = global_tick_count;
            if(!(GPIOB->IDR & (1u<<5))){
                led_index = (led_index + 1) % 6;
            }
        }
    }
}


void EXTI4_IRQHandler(void){
    EXTI->PR = EXTI_PR_PR4;
    if(global_tick_count - btn2_last >= BTN_FILTER_MS){
        btn2_last = global_tick_count;
        if(!(GPIOB->IDR & (1u<<4))){        // нажатие
            btn2_press = global_tick_count;
            hold_state = 1;                 // держим, до 2 с ещё не дошло
        }else{                              // отпускание
            if(hold_state == 1)             // отпустили раньше 2 с короткое
                freq_index = (freq_index + 1) % 3;
            hold_state = 0;                 // кнопка не нажата
        }
    }
}