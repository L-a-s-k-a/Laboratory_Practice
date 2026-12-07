#include "init.h"
/* Something */
uint8_t read_button1(void)
{
    static uint8_t button1_pressed = 0;
    uint8_t is_pressed = 0;

    if ((GPIOC->IDR & (1UL<<0)) !=0)
    {
        is_pressed = 1;
    }

    if (is_pressed == 1 && button1_pressed == 0)
    {
        for (volatile uint32_t i=0; i<10000; i++);
        if ((GPIOC->IDR & (1UL<<0)) !=0)
        {
            button1_pressed = 1;
            return 1;
        }
    }

    else if (is_pressed == 0 && button1_pressed == 1)
    {
        button1_pressed = 0;
    }
    return 0;
}

uint8_t read_button2(void)
{
    static uint8_t button2_pressed = 0;
    uint8_t is_pressed = 0;

    if ((GPIOC -> IDR & (1UL<<3)) != 0)
    {
        is_pressed =1;
    }
    
    if (is_pressed == 1 && button2_pressed == 0)
    {
        for (volatile uint32_t i=0; i<10000; i++);
        if ((GPIOC->IDR & (1UL<<3)) !=0)
        {
            button2_pressed = 1;
            return 1;
        }
    }

    else if (is_pressed == 0 && button2_pressed == 1)
    {
        button2_pressed = 0;
    }
    return 0;
}

uint8_t is_led_on(uint8_t led_number, uint8_t current_position, uint8_t leds_per_group)
{
    if (((led_number+6 - current_position) %6) < leds_per_group)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

int main(void)
{ 
    __GPIO_Config_Memory();
    __GPIO_Config_Def();
    __GPIO_Config_CMSIS();

    uint8_t leds_per_group = 1;
    uint8_t current_position = 0;
    uint8_t group_active = 0;

    while (1)
    {
        if (read_button1() == 1)
        {
            leds_per_group++;
            if (leds_per_group > 6)
            {
                leds_per_group = 1;
            }
            current_position = 0;
            group_active = 0;
        }

        if (read_button2() == 1)
        {
            if (group_active == 0)
            {
                group_active = 1;
                current_position = 0;
            }
            else if (leds_per_group == 6)
            {
                group_active = 0;
            }
            else
            {
                current_position = (current_position + leds_per_group) %6;
            }
        }

        if (group_active && is_led_on(0, current_position, leds_per_group))
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BS12);
        }
        else
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BR12);
        }

        if (group_active && is_led_on(1, current_position, leds_per_group))
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BS13);
        }
        else
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BR13);
        }

        if (group_active && is_led_on(2, current_position, leds_per_group))
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BS14);
        }
        else
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BR14);
        }

        if (group_active && is_led_on(3, current_position, leds_per_group))
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BS15);
        }
        else
        {
            BIT_SET(GPIOD->BSRR, GPIO_BSRR_BR15);
        }

        if (group_active && is_led_on(4, current_position, leds_per_group))
        {
            BIT_SET(GPIOE->BSRR, GPIO_BSRR_BS10);
        }
        else
        {
            BIT_SET(GPIOE->BSRR, GPIO_BSRR_BR10);
        }

        if (group_active && is_led_on(5, current_position, leds_per_group))
        {
            BIT_SET(GPIOE->BSRR, GPIO_BSRR_BS11);
        }
        else
        {
            BIT_SET(GPIOE->BSRR, GPIO_BSRR_BR11);
        }
    }
}