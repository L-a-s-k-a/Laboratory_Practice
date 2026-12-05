#include <init.h>        // Подключаем функции инициализации и управления светодиодами
#include <it_handlers.h>  // Подключаем обработчики прерываний и события кнопок

#define RANGE_COUNT  3U   // 3 диапазона частот всего
#define FREQ_COUNT   3U   // Количество частот в каждом диапазоне 

static const uint16_t BlinkHalfPeriodMs[RANGE_COUNT][FREQ_COUNT] = {  // двумерный массив: диапазон x частота
    {1250U, 385U, 250U},   // 0.4 Гц (1250 мс), 1.3 Гц (385 мс), 2.0 Гц (250 мс)
    { 833U, 313U, 227U},   // 0.6 Гц (833 мс), 1.6 Гц (313 мс), 2.2 Гц (227 мс)
    { 625U, 263U, 200U}    // 0.8 Гц (625 мс), 1.9 Гц (263 мс), 2.5 Гц (200 мс)
};

// Глобальные переменные для вьювера
volatile uint8_t LedsEnabled = 0;              // Сколько светодиодов включено (0..6)
volatile uint8_t SelectedLed = 0;              // Светодиод, выбранный для настройки частоты (0..5)
volatile uint8_t RangeIndex  = 0;              // Номер диапазона частот (0..2)
volatile uint8_t FreqIndex[LED_COUNT];         // Номер частоты каждого светодиода (0..2)
volatile uint8_t LedPhase[LED_COUNT];          // Фаза мерцания каждого светодиода: 1 - горит, 0 - погашен
static uint32_t LastToggle[LED_COUNT];         // Время последнего переключения фазы каждого светодиода (в мс)

volatile uint8_t  Debug_LedPhase_0 = 0;  // Фаза LED0 для STMViewer 
volatile uint8_t  Debug_LedPhase_1 = 0;  // Фаза LED1 для STMViewer
volatile uint8_t  Debug_LedPhase_2 = 0;  // Фаза LED2 для STMViewer
volatile uint8_t  Debug_LedPhase_3 = 0;  // Фаза LED3 для STMViewer
volatile uint8_t  Debug_LedPhase_4 = 0;  // Фаза LED4 для STMViewer
volatile uint8_t  Debug_LedPhase_5 = 0;  // Фаза LED5 для STMViewer
volatile uint16_t Debug_SelectedHalfPeriod = 0; // Текущий полупериод выбранного светодиода (для проверки частоты)

static void Led_Restart(uint8_t i)  // Функция сброса фазы мерцания светодиода (начинает с "горит")
{
    LedPhase[i]   = 1;  // Устанавливаем фазу в 1 (светодиод начинает с состояния "горит")
    LastToggle[i] = SysTickMs;  // Запоминаем текущее время как момент последнего переключения
}

static uint8_t Btn_TakeEvent(uint8_t b)  // Функция чтения и сброса события кнопки (атомарная операция)
{
    __disable_irq();  // Запрещаем прерывания (чтобы SysTick не изменил BtnEvent во время чтения)
    uint8_t e = BtnEvent[b];  // Читаем событие
    BtnEvent[b] = BTN_EVENT_NONE;  // Сбрасываем событие
    __enable_irq();  // Разрешаем прерывания
    return e;  // Возвращаем событие
}

int main(void)  // Главная функция программы 
{
    RCC_Ini();        // Инициализация тактирования 
    GPIO_Ini();       // Инициализация портов GPIO 
    EXTI_ITR_Ini();   // Инициализация прерываний по кнопкам 
    SysTick_Init();   // Инициализация системного таймера 

    for (uint8_t i = 0; i < LED_COUNT; i++) {  // Цикл инициализации всех 6 светодиодов
        FreqIndex[i] = 0;  // Устанавливаем частоту по умолчанию (индекс 0 - самая низкая)
        Led_Restart(i);    // Сбрасываем фазу мерцания (начинает с "горит")
    }

    while (1)  // Бесконечный цикл основной программы
    {
        // Кнопка 1 (PC13)
        switch (Btn_TakeEvent(BTN_1)) {  // Забираем событие кнопки 1 
        case BTN_EVENT_SHORT:            // Короткое нажатие: включить следующий светодиод 
            if (LedsEnabled < LED_COUNT) {  // Если ещё не все светодиоды включены
                Led_Restart(LedsEnabled);   // Новый светодиод стартует с фазы "горит" (сброс таймера мерцания)
                LedsEnabled++;  // Увеличиваем счётчик включенных светодиодов
            } else {  // Если все 6 уже включены
                LedsEnabled = 0;  // Выключаем все (сброс счётчика)
            }
            break;  
        case BTN_EVENT_HOLD:  // Удержание 2 сек: сменить частоту выбранного светодиода
            FreqIndex[SelectedLed] = (uint8_t)((FreqIndex[SelectedLed] + 1U) % FREQ_COUNT);  // Циклически меняем индекс частоты (0-1-2-0)
            Led_Restart(SelectedLed);  // Сбрасываем фазу мерцания выбранного светодиода
            break;  
        default:  // Если события нет (BTN_EVENT_NONE)
            break;  // Ничего не делаем
        }

        // Кнопка 2 (PF15)
        switch (Btn_TakeEvent(BTN_2)) {  // Забираем событие кнопки 2 
        case BTN_EVENT_SHORT:           // Короткое нажатие: выбрать следующий светодиод для настройки
            SelectedLed = (uint8_t)((SelectedLed + 1U) % LED_COUNT);  // Циклически меняем выбранный светодиод (0-1-...-5->0)
            break;  // 

        case BTN_EVENT_HOLD:    // Удержание 2 сек: сменить диапазон частот
            RangeIndex = (uint8_t)((RangeIndex + 1U) % RANGE_COUNT);  // Циклически меняем диапазон (0-1-2-0)
            break;  // Выход из switch

        default:  // Если события нет
            break;  // Ничего не делаем
        }

        // Мерцание и вывод
        for (uint8_t i = 0; i < LED_COUNT; i++) {  // Цикл по всем 6 светодиодам
            uint16_t half = BlinkHalfPeriodMs[RangeIndex][FreqIndex[i]];  // Получаем полупериод мерцания по диапазону и частоте)
            if (SysTickMs - LastToggle[i] >= half) {  // Если прошло время полупериода с последнего переключения
                LastToggle[i] += half;  // Сдвигаем время последнего переключения (+=, а не =, чтобы не накапливать ошибку)
                LedPhase[i] = !LedPhase[i];  // Инвертируем фазу (горит - погашен, погашен - горит)
            }

            if (i < LedsEnabled && LedPhase[i]) Led_On(i);  // Если светодиод активен и фаза = 1, включаем
            else                                Led_Off(i); // Иначе (неактивен или фаза = 0) выключаем
        }

        // ОБНОВЛЕНИЕ ПЕРЕМЕННЫХ ДЛЯ ВЬЮВЕРА
        Debug_LedPhase_0 = LedPhase[0];  // Копируем фазу LED0 в плоскую переменную для вьювера
        Debug_LedPhase_1 = LedPhase[1];  // Копируем фазу LED1
        Debug_LedPhase_2 = LedPhase[2];  // Копируем фазу LED2
        Debug_LedPhase_3 = LedPhase[3];  // Копируем фазу LED3
        Debug_LedPhase_4 = LedPhase[4];  // Копируем фазу LED4
        Debug_LedPhase_5 = LedPhase[5];  // Копируем фазу LED5
        
        // Сохраняем полупериод именно того светодиода, который сейчас выбран
        Debug_SelectedHalfPeriod = BlinkHalfPeriodMs[RangeIndex][FreqIndex[SelectedLed]];  // Текущий полупериод выбранного LED
}