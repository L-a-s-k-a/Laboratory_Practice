#include "init.h"

// Глобальные переменные для вывода графиков
uint8_t sig = 0;      // Выходной сигнал на светодиоде PB8 (0 или 1)
uint8_t mode = 0;     // Режим: 0 - ШИМ, 1 - ЧИМ
uint8_t cnt = 0;      // Счетчик таймера
uint8_t period = 100; // Период сигнала
uint8_t pulse = 50;   // Ширина импульса

uint8_t btn1 = 0;     // Кнопка 1 (PC12)
uint8_t btn2 = 0;     // Кнопка 2 (PC0)
uint8_t btn3 = 0;     // Кнопка 3 (PC3)

int main(void)
{
    GPIO_Ini(); // Инициализация портов GPIO

    uint8_t old_btn1 = 0;
    uint8_t old_btn2 = 0;
    uint8_t old_btn3 = 0;

    while (1)
    {
        // 1. Считываем кнопку 1 (PC12)
        if (READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_12) != 0)
        {
            btn1 = 1;
        }
        else
        {
            btn1 = 0;
        }

        // 2. Считываем кнопку 2 (PC0)
        if (READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_0) != 0)
        {
            btn2 = 1;
        }
        else
        {
            btn2 = 0;
        }

        // 3. Считываем кнопку 3 (PC3)
        if (READ_BIT(GPIOC->IDR, GPIO_IDR_IDR_3) != 0)
        {
            btn3 = 1;
        }
        else
        {
            btn3 = 0;
        }

        // Нажатие Кнопки 3 (PC3) - переключение ШИМ / ЧИМ
        if (btn3 == 1 && old_btn3 == 0)
        {
            if (mode == 0)
            {
                mode = 1; // Включаем ЧИМ
                pulse = 30;
                SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS13); // ЗВключаем светодиод PB13
            }
            else
            {
                mode = 0; // Включаем ШИМ
                period = 100;
                pulse = 50;
                SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR13); // Выключаем светодиод PB13
            }
            cnt = 0;
            for (volatile int i = 0; i < 100000; i++); // Задержка от дребезга
        }
        old_btn3 = btn3;

        // Кнопка 1 (PC12) - увеличение
        if (btn1 == 1 && old_btn1 == 0)
        {
            if (mode == 0)
            {
                // В режиме ШИМ увеличиваем ширину импульса
                if (pulse < 90)
                {
                    pulse = pulse + 15;
                }
            }
            else
            {
                // В режиме ЧИМ увеличиваем частоту (уменьшаем период)
                if (period > 40)
                {
                    period = period - 20;
                }
            }
            for (volatile int i = 0; i < 100000; i++);
        }
        old_btn1 = btn1;

        // Нажатие Кнопки 2 (PC0) - уменьшение
        if (btn2 == 1 && old_btn2 == 0)
        {
            if (mode == 0)
            {
                // В ШИМ уменьшаем ширину импульса
                if (pulse > 15)
                {
                    pulse = pulse - 15;
                }
            }
            else
            {
                // В ЧИМ уменьшаем частоту (увеличиваем период)
                if (period < 180)
                {
                    period = period + 20;
                }
            }
            for (volatile int i = 0; i < 100000; i++);
        }
        old_btn2 = btn2;

        // Формирование сигнала ШИМ / ЧИМ на PB8
        cnt++;
        if (cnt >= period)
        {
            cnt = 0;
        }

        if (cnt < pulse)
        {
            sig = 1;
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS8); // Включаем PB8
        }
        else
        {
            sig = 0;
            SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR8); // Выключаем PB8
        }

        // Небольшая задержка одного отсчета для STMViewer
        for (volatile int i = 0; i < 6000; i++);
    }
}
