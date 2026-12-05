#include "it_handlers.h"  

volatile uint32_t SysTickMs = 0;  // Глобальный счётчик мс
volatile uint8_t  BtnEvent[BTN_COUNT] = {BTN_EVENT_NONE, BTN_EVENT_NONE}; // Массив событий кнопок (инициализирован "нет события")
volatile uint8_t  BtnState[BTN_COUNT] = {0, 0};   // Массив состояний кнопок (0 = отпущена, инициализировано)

static GPIO_TypeDef * const BtnPort[BTN_COUNT] = {GPIOC, GPIOF}; // Массив указателей на порты кнопок (const - не меняется, static - виден только в этом файле)
static const uint8_t        BtnPin [BTN_COUNT] = {13U,   15U};   // Массив номеров пинов кнопок (PC13 и PF15)

static volatile uint8_t  BtnEdgeFlag[BTN_COUNT];   // Флаг "был фронт на линии кнопки" (устанавливается в EXTI, сбрасывается в SysTick)
static volatile uint32_t BtnEdgeTime[BTN_COUNT];   // Время последнего фронта (в мс, берётся из SysTickMs)
static uint32_t          BtnPressTime[BTN_COUNT];  // Момент нажатия кнопки 

// ОТЛАДОЧНАЯ ПЕРЕМЕННАЯ ДЛЯ STMVIEWER
volatile uint32_t Debug_Btn1_HoldDuration = 0;  // Сколько мс держали кнопку 1 
volatile uint32_t Debug_Btn2_HoldDuration = 0;  // Сколько мс держали кнопку 2 

void EXTI15_10_IRQHandler(void)  // Обработчик прерывания от линий EXTI10..EXTI15
{
    for (uint8_t b = 0; b < BTN_COUNT; b++) {  // Цикл по обеим кнопкам
        uint32_t mask = 1UL << BtnPin[b];  // Формируем маску для текущей кнопки (бит 13 или бит 15)
        if (READ_BIT(EXTI->PR, mask)) {  // Проверяем, установлен ли флаг pending для этой линии
            WRITE_REG(EXTI->PR, mask);     // Сбрасываем флаг записью 1 в бит 
            BtnEdgeTime[b] = SysTickMs;    // Запоминаем время фронта (текущее значение счётчика мс)
            BtnEdgeFlag[b] = 1;            // Устанавливаем флаг "был фронт" (обработаем в SysTick_Handler)
        }
    }
}

void SysTick_Handler(void)  // Обработчик прерывания системного таймера 
{
    SysTickMs++;  // Инкрементируем глобальный счётчик миллисекунд

    for (uint8_t b = 0; b < BTN_COUNT; b++) {  // Цикл по обеим кнопкам
        if (BtnEdgeFlag[b] && (SysTickMs - BtnEdgeTime[b] >= DEBOUNCE_MS)) {  // Если был фронт и прошло 30 мс (дребезг закончился)
            BtnEdgeFlag[b] = 0;  // Сбрасываем флаг фронта
            uint8_t level = (BtnPort[b]->IDR & (1UL << BtnPin[b])) ? 1U : 0U;  // Читаем устойчивый уровень пина (1 или 0)
            if (b == BTN_2) level = !level;  // Для кнопки 2 инвертируем (Pull-Up: нажатие = 0, но мы хотим 1)

            if (level != BtnState[b]) {  // Если состояние изменилось (нажатие или отпускание)
                BtnState[b] = level;  // Запоминаем новое состояние
                if (level) {                                   // Нажата
                    BtnPressTime[b] = SysTickMs;  // Запоминаем время нажатия
                } else {                                       // Отпущена
                    uint32_t duration = SysTickMs - BtnPressTime[b];  // Вычисляем длительность нажатия
                    
                    // Сохраняем длительность для кнопки 2
                    if (b == BTN_1) Debug_Btn1_HoldDuration = duration;  // Сохраняем для вьювера (кнопка 1)
                    else
                        Debug_Btn2_HoldDuration = duration;  // Сохраняем для вьювера (кнопка 2)
                    
                    if (duration >= HOLD_MS) {  // Если нажатие длилось 2+ секунды
                        BtnEvent[b] = BTN_EVENT_HOLD;  // Формируем событие "удержание"
                    } else {  // Иначе (короткое нажатие)
                        BtnEvent[b] = BTN_EVENT_SHORT;  // Формируем событие "короткое нажатие"
                    }
                }
            }
        }
    }
}