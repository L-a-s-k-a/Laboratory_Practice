#include "init.h"


// задержка для кнопки
static void delay_button(void)
{
    for(int i = 0; i < 100000; i++);
}


// проверка нажатия кнопки PE11
int button_PE11_pressed(void)
{
    if((GPIOE->IDR & (1UL << 11)) == 0)
    {
        // Ждём отпускания кнопки
        while((GPIOE->IDR & (1UL << 11)) == 0)
        {
        }

        delay_button();
        return 1;
    }

    return 0;
}


// Проверка нажатия кнопки PF14
int button_PF14_pressed(void)
{
    if((GPIOF->IDR & (1UL << 14)) == 0)
    {
        // Ждём отпускания кнопки
        while((GPIOF->IDR & (1UL << 14)) == 0)
        {
        }

        delay_button();
        return 1;
    }

    return 0;
}


// Переключение PF14 в режим выхода
void PF14_Output(void)
{
    // убеждаемся, что кнопка PF14 отпущена
    while((GPIOF->IDR & (1UL << 14)) == 0)
    {
    }

    // отключаем подтяжку PF14
    CLEAR_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPDR14_0 | GPIO_PUPDR_PUPDR14_1);

    // настраиваем PF14 как Output (01)
    CLEAR_BIT(GPIOF->MODER, GPIO_MODER_MODE14_0 | GPIO_MODER_MODE14_1);
    SET_BIT(GPIOF->MODER, GPIO_MODER_MODE14_0);

    // включаем светодиод PF14 через BSRR
    GPIOF->BSRR = (1UL << 14);
}


// Возвращение PF14 в режим входа
void PF14_Input(void)
{
    // Настраиваем PF14 как Input (00)
    CLEAR_BIT(GPIOF->MODER, GPIO_MODER_MODE14_0 | GPIO_MODER_MODE14_1);

    // Включаем Pull-Up
    CLEAR_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPDR14_0 | GPIO_PUPDR_PUPDR14_1);
    SET_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPDR14_0);

    // выключаем светодиод PF14 через BSRR
    GPIOF->BSRR = (1UL << 30); 
}


int main(void)
{
    delay_button();

    GPIOF_INI();
    GPIOE_PE11();
    GPIO_Ini();

    uint8_t led = 0;
    uint8_t press_count = 0;
    uint8_t pf14_output = 0;

    while(1)
    {
        // вторая кнопка PE11 (D5)

        if(button_PE11_pressed())
        {
            press_count++;

            // Каждое пятое нажатие
            if(press_count == 5)
            {
                press_count = 0;

                // Переключаем режим PF14
                if(pf14_output == 0)
                {
                    PF14_Output();
                    pf14_output = 1;
                }
                else
                {
                    PF14_Input();
                    pf14_output = 0;
                }
                delay_button();
            }
        }

        // первая кнопка PF14 (D4) + светодиод параллельно
        // Работаем с первой кнопкой только в режиме Input
        if(pf14_output == 0)
        {
            if(button_PF14_pressed())
            {
                // Включаем светодиоды поочерёдно

                if(led == 0)
                {
                    GPIOF->BSRR = GPIO_BSRR_BS13;
                    delay_button();
                }
                else if(led == 1)
                {
                    GPIOF->BSRR = GPIO_BSRR_BS12;
                    delay_button();
                }
                else if(led == 2)
                {
                    GPIOF->BSRR = GPIO_BSRR_BS15;
                    delay_button();
                }
                else
                {
                    // Все три светодиода выключаем
                    GPIOF->BSRR = GPIO_BSRR_BR13 | GPIO_BSRR_BR12 | GPIO_BSRR_BR15;

                    led = 0;
                    delay_button();
                    continue;
                }

                led++;
            }
        }
    }
}