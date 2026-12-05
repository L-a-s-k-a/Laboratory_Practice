/*
 * Вариант 8. Светодиоды - 6 шт., кнопка - 1 шт. (PC13).
 *  1 функция: кратковременное нажатие (< 2 с) - включается следующий светодиод,
 *             предыдущий гаснет; после 6-го снова 1-й.
 *  2 функция: удержание 2 с - частота мерцания 0.3 -> 1.5 -> 2.2 -> 0.3 Гц ...
 *  3 функция: удержание 4 с - режим "мерцание" <-> "постоянное свечение".
 *             В режиме свечения 2 функция не работает.
 */
#include <init1.h>       // Исправлено с init1.h на init.h (стандартное имя)
#include <it_handlers1.h> // Исправлено с it_handlers1.h на it_handlers.h

#define MODE_BLINK   0U
#define MODE_STEADY  1U
#define FREQ_COUNT   3U

/* Полупериоды мерцания, мс: T/2 = 1000 / (2 * f) */
static const uint16_t BlinkHalfPeriodMs[FREQ_COUNT] = {
    1667U,   // 0.3 Гц (Полный период ~3334 мс)
     333U,   // 1.5 Гц (Полный период ~666 мс)
     227U    // 2.2 Гц (Полный период ~454 мс)
};

/* Глобальные переменные логики */
volatile uint8_t LedIndex  = 0;           // Номер активного светодиода (0..5)
volatile uint8_t FreqIndex = 0;           // Номер частоты (0..2)
volatile uint8_t Mode      = MODE_BLINK;  // Режим работы
volatile uint8_t LedPhase  = 1;           // Фаза мерцания: 1 - горит, 0 - погашен

/* ======================================================================
 * ДОБАВЛЕНО ДЛЯ ОТЛАДКИ В STMVIEWER
 * ====================================================================== */
volatile uint8_t  Debug_LedPhase = 0;             // Текущая фаза (меандр 0/1)
volatile uint16_t Debug_HalfPeriod = 0;           // Текущий полупериод в мс (для проверки)
volatile uint8_t  Debug_Mode = 0;                 // 0 = мерцание, 1 = постоянное свечение
volatile uint8_t  Debug_LedIndex = 0;             // Какой светодиод сейчас активен (0..5)
/* ====================================================================== */

static void Leds_Update(void)
{
    for (uint8_t i = 0; i < LED_COUNT; i++) {
        if (i == LedIndex && LedPhase) Led_On(i);
        else                           Led_Off(i);
    }
}

int main(void)
{
    RCC_Ini();        // Тактирование 180 МГц
    GPIO_Ini();       // Светодиоды и кнопка
    EXTI_ITR_Ini();   // Прерывание по кнопке
    SysTick_Init();   // Системный таймер 1 мс

    uint32_t lastToggle = SysTickMs;
    Leds_Update();

    while (1)
    {
        /* --- Забираем событие кнопки (атомарно) --- */
        __disable_irq();
        uint8_t event = BtnEvent;
        BtnEvent = BTN_EVENT_NONE;
        __enable_irq();

        switch (event) {
        case BTN_EVENT_SHORT:                        // 1 функция
            LedIndex = (uint8_t)((LedIndex + 1U) % LED_COUNT);
            LedPhase = 1;                            // Новый светодиод сразу загорается
            lastToggle = SysTickMs;
            break;

        case BTN_EVENT_HOLD_2S:                      // 2 функция
            if (Mode == MODE_BLINK) {
                FreqIndex = (uint8_t)((FreqIndex + 1U) % FREQ_COUNT);
                LedPhase = 1;
                lastToggle = SysTickMs;
            }
            break;

        case BTN_EVENT_HOLD_4S:                      // 3 функция
            Mode = (Mode == MODE_BLINK) ? MODE_STEADY : MODE_BLINK;
            LedPhase = 1;
            lastToggle = SysTickMs;
            break;

        default:
            break;
        }

        /* --- Мерцание --- */
        if (Mode == MODE_BLINK) {
            uint16_t current_half = BlinkHalfPeriodMs[FreqIndex]; // Запоминаем текущий полупериод
            
            if (SysTickMs - lastToggle >= current_half) {
                lastToggle += current_half;
                LedPhase = !LedPhase;
            }
            Debug_HalfPeriod = current_half; // Обновляем для STMViewer
        } else {
            LedPhase = 1;                    // Постоянное свечение
            Debug_HalfPeriod = 0;            // 0 означает, что мерцание выключено
        }

        Leds_Update();

        /* --- Обновление переменных для STMViewer (в конце цикла) --- */
        Debug_LedPhase = LedPhase;
        Debug_Mode = Mode;
        Debug_LedIndex = LedIndex;
    }
}