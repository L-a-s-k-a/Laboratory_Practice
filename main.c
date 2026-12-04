#include "init.h"

volatile uint32_t global_tick_count = 0;
volatile uint8_t led_index   = 0;   // какой LED горит (0..5)
volatile uint8_t freq_index  = 0;   // 0=0.2Гц 1=0.8Гц 2=1.3Гц
volatile uint8_t mode_steady = 0;   // 0=мерцание 1=свечение
volatile uint8_t hold_state  = 0;   // 0=не нажата, 1=держим <2с, 2=дошло до 2с

volatile uint8_t  led_on       = 0;   
volatile uint32_t rise_tick    = 0;   
volatile uint32_t btn2_hold_ms = 0;   

extern volatile uint32_t btn2_press; 

#define HALF_02HZ 2500   // полупериод 0.2 Гц
#define HALF_08HZ 625    // полупериод 0.8 Гц
#define HALF_13HZ 385    // полупериод 1.3 Гц

int main(void){
    __RCC_Config();
    __GPIO_Config();
    __ITR_Config();
    SysTick_Init_Config();

    uint32_t blink_last = 0;
    uint8_t  blink_on   = 1;

    while(1){
        /* счётчик удержания: линейно растёт, пока кнопка нажата */
        if(!(GPIOB->IDR & (1u<<4)))
            btn2_hold_ms = global_tick_count - btn2_press;
        else
            btn2_hold_ms = 0;

        /* переключение режима ровно при 2 с удержания */
        if(hold_state == 1 && (global_tick_count - btn2_press >= HOLD_MS)){
            hold_state = 2;              // дошли до 2 с
            mode_steady = !mode_steady;  // переключаем режим прямо сейчас
        }

        /* выбираем полупериод по текущей частоте */
        uint16_t half;
        if(freq_index == 0)      half = HALF_02HZ;
        else if(freq_index == 1) half = HALF_08HZ;
        else                     half = HALF_13HZ;

        /* фаза мерцания */
        if(global_tick_count - blink_last >= half){
            blink_last = global_tick_count;
            blink_on = !blink_on;
            if(blink_on) rise_tick = global_tick_count;
        }
        uint8_t on = mode_steady ? 1 : blink_on;
        led_on = on;

        /* гасим все шесть */
        GPIOA->BSRR = GPIO_BSRR_BR6 | GPIO_BSRR_BR7 | GPIO_BSRR_BR9;
        GPIOB->BSRR = GPIO_BSRR_BR6 | GPIO_BSRR_BR9;
        GPIOC->BSRR = GPIO_BSRR_BR7;

        /* зажигаем выбранный */
        if(on){
            switch(led_index){
                case 0: GPIOA->BSRR = GPIO_BSRR_BS9; break;   // D8
                case 1: GPIOC->BSRR = GPIO_BSRR_BS7; break;   // D9
                case 2: GPIOB->BSRR = GPIO_BSRR_BS6; break;   // D10
                case 3: GPIOA->BSRR = GPIO_BSRR_BS7; break;   // D11
                case 4: GPIOA->BSRR = GPIO_BSRR_BS6; break;   // D12
                case 5: GPIOB->BSRR = GPIO_BSRR_BS9; break;   // D14
            }
        }
    }
}