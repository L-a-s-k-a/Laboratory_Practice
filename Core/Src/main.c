#include "stm32f4xx.h"
#include "init.h"

void delay_ms(uint32_t ms)
{
    SysTick->LOAD = SystemCoreClock / 1000U - 1U;
    SysTick->VAL = 0;
    SysTick->CTRL = 5;

    for (uint32_t i = 0; i < ms; i++)
    {
        while (!(SysTick->CTRL & (1U << 16)));
    }

    SysTick->CTRL = 0;
}

// Управление отдельным светодиодом
void LED_Set(uint8_t number, uint8_t on)
{
    switch (number)
    {
        case 0:
            GPIOA->BSRR = on ? (1U << 3) : (1U << 19);
            break;

        case 1:
            GPIOC->BSRR = on ? (1U << 0) : (1U << 16);
            break;

        case 2:
            GPIOC->BSRR = on ? (1U << 3) : (1U << 19);
            break;
    }
}

// Структура для защиты кнопок от дребезга
typedef struct
{
    uint8_t stable;
    uint8_t count;
} Button;

// Возвращает 1 при новом нажатии
uint8_t Button_Pressed(uint8_t pin, Button *btn)
{
    uint8_t pressed = (GPIOF->IDR & (1U << pin)) == 0U;

    if (pressed == btn->stable)
    {
        btn->count = 0;
    }
    else
    {
        btn->count++;

        if (btn->count >= 3)
        {
            btn->stable = pressed;
            btn->count = 0;

            if (pressed)
                return 1;
        }
    }

    return 0;
}

int main(void)
{
    SystemCoreClockUpdate();
    GPIO_Init();

    Button btn1 = {0, 0}; // PF3 - пошаговое управление светодиодами
    Button btn2 = {0, 0}; // PF5 - смена режима (включение/выключение)

    uint8_t mode = 1;     // 1 - режим включения, 0 - режим выключения
    uint8_t led = 0;      // Индекс текущего светодиода (0, 1 или 2)

    while (1)
    {
        // PF5 - смена режима
        if (Button_Pressed(5, &btn2))
        {
            mode = !mode;
            led = 0; // ВАЖНО: сбрасываем индекс, чтобы новая последовательность 
                     // всегда начиналась строго с первого (0-го) светодиода
        }

        // PF3 - включение или выключение одного светодиода последовательно
        if (Button_Pressed(3, &btn1))
        {
            if (led < 3)
            {
                LED_Set(led, mode); // Применяем текущий режим к текущему светодиоду
                led++;              // Готовим индекс для следующего нажатия
            }
        }

        delay_ms(10); // Задержка для стабильной работы антидребезга
    }
}