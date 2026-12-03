#include "init.h"

//глобальные переменные
uint8_t short_tap = 0; //флаг короткого нажатия
uint8_t long_tap = 0;  //флаг долгого нажатия

uint32_t ms_counter = 0; //таймер для считывания кнопки 

uint8_t led_mode = 1;         //текущий режим светодиодов (1 или 2)
uint8_t freq_index_1 = 0;     //индекс частоты для 1 режима (0, 1, 2)
uint8_t freq_index_2 = 0;     //индекс частоты для 2 режима (0, 1, 2)
uint8_t led_index = 0;        //текущий номер горящего светодиода (0..5 или 0..2)

uint32_t last_toggle_time = 0; //время последнего переключения светодиодов

// Массивы периодов в миллисекундах (1000 / Частота)
// Режим 1: 0.4 Гц, 1.9 Гц, 2.6 Гц
uint32_t periods_mode1[3] = {2500, 526, 385}; 

// Режим 2: 0.3 Гц, 1.6 Гц, 2.3 Гц
uint32_t periods_mode2[3] = {3333, 625, 435}; 

//вспомогательные функции

//функция включения конкретного светодиода (0..5)
void turn_on_led(uint8_t led_index) {
    if (led_index <= 2){
        SET_BIT(GPIOB->BSRR, (1 << led_index));          // Устанавливаем бит установки
    }
    else {
        if ((led_index == 3) | (led_index == 4)){
            SET_BIT(GPIOB->BSRR, (1 << led_index + 2));          // Устанавливаем бит установки
        }
        else {
            SET_BIT(GPIOB->BSRR, (1 << led_index + 3));          // Устанавливаем бит установки
        }
        
    }
}

void turn_off_all(void) {
    SET_BIT(GPIOB->BSRR, (1 << 16));          //устанавливаем бит установки
    SET_BIT(GPIOB->BSRR, (1 << 17));
    SET_BIT(GPIOB->BSRR, (1 << 18));
    SET_BIT(GPIOB->BSRR, (1 << 21));
    SET_BIT(GPIOB->BSRR, (1 << 22));
    SET_BIT(GPIOB->BSRR, (1 << 24));
}

int main(void) {
    //Инициализация всей периферии
    RCC_Init();
    GPIO_Init();
    EXTI_Init();
    SysTick_Init();

    // Включаем первый светодиод для старта
    turn_on_led(led_index); 

    while (1) {
        //обработка кнопки
        if (short_tap) {
            short_tap = 0; // Сбрасываем флаг
            led_mode = (led_mode == 1) ? 2 : 1; // условие ? выражение_если_истинно : выражение_если_ложно
            led_index = 0; // Сбрасываем индекс светодиода
            last_toggle_time = 0; ; // Сбрасываем таймер, чтобы сразу переключилось
            turn_off_all();
        }

        if (long_tap) {
            long_tap = 0; // Сбрасываем флаг
            if (led_mode == 1) {
                freq_index_1 = (freq_index_1 + 1) % 3; // Для цикличности 0 -> 1 -> 2 -> 0
            } else {
                freq_index_2 = (freq_index_2 + 1) % 3;
            }
            last_toggle_time = 0; // Сбрасываем таймер
        }

        //мигание
        // Определяем текущий период в зависимости от режима
        uint32_t current_period;
        if (led_mode == 1) {
            current_period = periods_mode1[freq_index_1];
        } else {
            current_period = periods_mode2[freq_index_2];
        }

        // Проверяем, прошло ли нужное время
        if (last_toggle_time >= current_period) {
            last_toggle_time = 0; // Запоминаем время этого переключения

            turn_off_all(); // Выключаем всё перед включением новых

            if (led_mode == 1) {
                // 1 режим: горит один светодиод
                turn_on_led(led_index);
                led_index = (led_index + 1) % 6; // 0, 1, 2, 3, 4, 5, 0...
            } 
            else {
                // 2 режим: горит пара
                turn_on_led(led_index);
                turn_on_led(led_index + 3);
                led_index = (led_index + 1) % 3; // 0, 1, 2, 0...
            }
        }
    }
}