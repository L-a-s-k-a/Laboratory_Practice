/*
#ifndef MAIN_H
#define MAIN_H

#include "init.h"

#define LED_COUNT       4
#define PWM_PERIOD_MS   4     // период ШИМ  4мс для 4 режимов яркости, чтобы  было возможно реализовать
целочисленные значения для каждого уровня 
#define BRIGHT_MIN      1     // уровень 1 = 1 мс  25 % 
#define BRIGHT_MAX      4     // уровень 4 = 4 мс  100 % 
#define BRIGHT_START    2     //стартовые 50 % 
#define DEBOUNCE_TICKS  8     // 8 тиков * 4 мс = 32 мс антидребезга
#define LONG_TICKS      250   // 250 тиков * 4мс = 1с порог длинного нажатия 

// Показать первые count светодиодов, остальные погасить 
void leds_show(uint8_t count)
{
    for (uint8_t i = 1; i <= LED_COUNT; i++) {
        if (i <= count) led_on(i);
        else            led_off(i);
    }
}

// Один период ШИМ = один системный тик 
void pwm_tick(uint8_t count, uint8_t level)
{
        leds_show(count);
        delay_ms(level);
    if (level<PWM_PERIOD_MS)
    {
        leds_show(0);
        delay_ms((uint8_t)(PWM_PERIOD_MS - level));
    } 
}

uint8_t  pressed[2];   // нажата ли сейчас 
uint8_t  was_long[2];  // было ли длинное в этом удержании 
uint16_t  holded[2];  // счетчик тиков для удержания 

void btn_event(uint8_t num, uint8_t *count, uint8_t *bright) 
{
    uint8_t raw = btn_pressed(num); // 1 нажата, 0 отпущена
    uint8_t btn_num_index= num-1;

    if (raw) // обработка кнопки на нажатие
    {
        if(!pressed[btn_num_index]) // была ли до этого нажата
        {
            delay_ms(DEBOUNCE_TICKS*4); 
            if(raw)
            {
            pressed[btn_num_index]=1;
            was_long[btn_num_index]=0;
            holded[btn_num_index]=0;
            }
            
        }

        else if (!was_long[btn_num_index]) // если не было длинного в цикле
        {
          holded[btn_num_index]++;
          if(holded[btn_num_index]>=LONG_TICKS)
          {
            was_long[btn_num_index]=1;
            switch(num)
            {
                case 1:
                if (*bright<BRIGHT_MAX)(*bright)++; break;
                case 2:
                if (*bright>BRIGHT_MIN)(*bright)--;break;
            }
          }  
        }
        
    }
    else
        {
            if(pressed[btn_num_index]) // отжали
            {
                if(!was_long[btn_num_index]) //  не было длинное
                {
                    switch(num)
                    {
                        case 1:
                        if (*count<LED_COUNT)(*count)++;break;
                        case 2:
                        if (*count>0)(*count)--;break;
                    }
                }
            }
            pressed[btn_num_index]=0;
        }
}

#endif 
*/