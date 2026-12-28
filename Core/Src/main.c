#include "init.h"


#define HOLD_TIME_MS      2000U   ///Время удержания для "долгого" нажатия
#define DEBOUNCE_MS       30U     ///Время успокоения дребезга контактов
#define BTN_PRESSED_LEVEL 1U      ///Уровень на пине при нажатой кнопке (кнопка -> 3V3)


///   диапазон 1: 0.3 / 1.0 / 1.4 Гц
///   диапазон 2: 0.4 / 1.2 / 1.7 Гц
///   диапазон 3: 0.5 / 1.6 / 1.9 Гц

#define RANGE_COUNT 3
#define FREQ_COUNT  3
const uint16_t FreqRanges[RANGE_COUNT][FREQ_COUNT] = {
    { 30, 100, 140},
    { 40, 120, 170},
    { 50, 160, 190}
};

/// Полупериод мерцания (мс) по частоте в сотых долях Гц
#define HALF_PERIOD_MS(centiHz) (50000U / (centiHz))

///Глобальные переменные для MCUViewer 


volatile uint32_t Tick;                    ///Системное время, мс
float    LedFreq1;                ///Частота мерцания светодиода 1, Гц
float    LedFreq2;                ///Частота мерцания светодиода 2, Гц
float    LedFreq3;                ///Частота мерцания светодиода 3, Гц
float    LedFreq4;                ///Частота мерцания светодиода 4, Гц
float    LedFreq5;                ///Частота мерцания светодиода 5, Гц
float    LedFreq6;                ///Частота мерцания светодиода 6, Гц
uint8_t  LedState1;                ///Текущее состояние светодиода 1 (0/1)
uint8_t  LedState2;                ///Текущее состояние светодиода 2 (0/1)
uint8_t  LedState3;                ///Текущее состояние светодиода 3 (0/1)
uint8_t  LedState4;                ///Текущее состояние светодиода 4 (0/1)
uint8_t  LedState5;                ///Текущее состояние светодиода 5 (0/1)
uint8_t  LedState6;                ///Текущее состояние светодиода 6 (0/1)
uint8_t  LedsOn;                  ///Сколько светодиодов включено (0..6)
uint8_t  SelectedLed;             ///Выбранный (настраиваемый) светодиод, 1..6
uint8_t  FreqRangeMode;           ///Режим: текущий диапазон частот, 1..3
uint8_t  Btn1Pressed;             ///Кнопка 1 (PG0) нажата (0/1)
uint8_t  Btn2Pressed;             ///Кнопка 2 (PC13) нажата (0/1)
uint32_t Btn1HoldMs;              ///Сколько мс удерживается кнопка 1
uint32_t Btn2HoldMs;              ///Сколько мс удерживается кнопка 2
uint8_t  Btn1Event;               ///Последнее событие кнопки 1: 0 - нет, 1 - нажатие, 2 - удержание
uint8_t  Btn2Event;               ///Последнее событие кнопки 2: 0 - нет, 1 - нажатие, 2 - удержание

///Системное время

void SysTick_Handler(void){
    Tick++;
}

///Кнопки 

typedef enum { EV_NONE = 0, EV_SHORT, EV_HOLD } BtnEvent_t;

typedef struct {
    GPIO_TypeDef  *port;
    uint32_t       mask;
    volatile uint32_t edgeTime;  ///Время последнего фронта (пишется из прерывания)
    uint8_t        pressed;      ///Отфильтрованное состояние кнопки
    uint8_t        holdDone;     ///Удержание уже обработано
    uint32_t       pressTime;    ///Момент нажатия
} Button_t;

Button_t Btn[2] = {
    {GPIOG, GPIO_IDR_ID0,  0, 0, 0, 0},   ///Кнопка 1 - PG0
    {GPIOC, GPIO_IDR_ID13, 0, 0, 0, 0}    ///Кнопка 2 - PC13
};

///фиксируем момент фронта 
void EXTI0_IRQHandler(void){
    SET_BIT(EXTI->PR, EXTI_PR_PR0);       ///Сброс флага прерывания
    Btn[0].edgeTime = Tick;
}

void EXTI15_10_IRQHandler(void){
    SET_BIT(EXTI->PR, EXTI_PR_PR13);      ///Сброс флага прерывания
    Btn[1].edgeTime = Tick;
}

/// Фильтрация дребезга
BtnEvent_t Button_Update(Button_t *b){
    uint8_t raw = ((b->port->IDR & b->mask) != 0U) == (BTN_PRESSED_LEVEL != 0U);
    uint32_t now = Tick;

    if(raw != b->pressed && (now - b->edgeTime) >= DEBOUNCE_MS){
        b->pressed = raw;
        if(raw){                           ///Нажатие
            b->pressTime = now;
            b->holdDone  = 0;
        }
        else if(!b->holdDone){             ///Отпускание без удержания
            return EV_SHORT;
        }
    }
    else if(b->pressed && !b->holdDone && (now - b->pressTime) >= HOLD_TIME_MS){
        b->holdDone = 1;
        return EV_HOLD;
    }
    return EV_NONE;
}

///Состояние гирлянды

uint8_t  SelLed;                    ///Номер настраиваемого светодиода (0..5)
uint8_t  RangeIdx;                  ///Текущий диапазон частот (0..2)
uint8_t  FreqIdx[LED_COUNT];        ///Номер частоты в диапазоне у каждого светодиода
uint16_t HalfPeriod[LED_COUNT];     ///Полупериод мерцания каждого светодиода, мс
uint32_t Phase[LED_COUNT];          ///Момент начала мерцания каждого светодиода

/// Запись частоты светодиода 
void LedFreq_Set(uint8_t i, uint16_t centiHz){
    float f = centiHz / 100.0f;
    switch(i){
        case 0: LedFreq1 = f; break;
        case 1: LedFreq2 = f; break;
        case 2: LedFreq3 = f; break;
        case 3: LedFreq4 = f; break;
        case 4: LedFreq5 = f; break;
        default: LedFreq6 = f; break;
    }
}

void LED_Write(uint8_t i, uint8_t on){
    if(on) SET_BIT(Leds[i].port->BSRR, 1U << Leds[i].pin);
    else   SET_BIT(Leds[i].port->BSRR, 1U << (Leds[i].pin + 16U));
    switch(i){
        case 0: LedState1 = on; break;
        case 1: LedState2 = on; break;
        case 2: LedState3 = on; break;
        case 3: LedState4 = on; break;
        case 4: LedState5 = on; break;
        default: LedState6 = on; break;
    }
}

int main(void)
{
    RCC_Ini();        ///Инициализация системы тактирования RCC
    GPIO_Ini();       ///Инициализация портов GPIO
    EXTI_ITR_Ini();   ///Инициализация контроллера прерываний
    SysTick_Init();   ///Инициализация системного таймера

    for(uint8_t i = 0; i < LED_COUNT; i++){
        FreqIdx[i]    = 0;
        HalfPeriod[i] = HALF_PERIOD_MS(FreqRanges[0][0]);
        LedFreq_Set(i, FreqRanges[0][0]);
    }
    SelectedLed   = 1;
    FreqRangeMode = 1;

    while (1)
    {
        ///Кнопка 1
        BtnEvent_t e1 = Button_Update(&Btn[0]);

        if(e1 == EV_HOLD){
            ///вкл след светодиод,
            if(LedsOn >= LED_COUNT){
                LedsOn = 0;
            } else {
                Phase[LedsOn] = Tick;      ///Новый светодиод начинает мерцать с включения
                LedsOn++;
            }
        }
        else if(e1 == EV_SHORT){
            ///след частота из выбранного диапазона
            FreqIdx[SelLed]    = (FreqIdx[SelLed] + 1U) % FREQ_COUNT;
            HalfPeriod[SelLed] = HALF_PERIOD_MS(FreqRanges[RangeIdx][FreqIdx[SelLed]]);
            LedFreq_Set(SelLed, FreqRanges[RangeIdx][FreqIdx[SelLed]]);
            Phase[SelLed]      = Tick;
        }

        ///Кнопка 2
        BtnEvent_t e2 = Button_Update(&Btn[1]);

        if(e2 == EV_SHORT){
            RangeIdx = (RangeIdx + 1U) % RANGE_COUNT;   ///Следующий диапазон частот
            FreqRangeMode = RangeIdx + 1U;
        }
        else if(e2 == EV_HOLD){
            SelLed = (SelLed + 1U) % LED_COUNT;         ///1 -> 2 -> ... -> 6 -> 1
            SelectedLed = SelLed + 1U;
        }

        ///Переменные для MCUViewer 
        if(e1 != EV_NONE) Btn1Event = e1;
        if(e2 != EV_NONE) Btn2Event = e2;
        Btn1Pressed = Btn[0].pressed;
        Btn2Pressed = Btn[1].pressed;
        Btn1HoldMs  = Btn[0].pressed ? (Tick - Btn[0].pressTime) : 0U;
        Btn2HoldMs  = Btn[1].pressed ? (Tick - Btn[1].pressTime) : 0U;

        ///Мерцание светодиодов
        uint32_t now = Tick;
        for(uint8_t i = 0; i < LED_COUNT; i++){
            uint8_t on = 0;
            if(i < LedsOn){
                on = (((now - Phase[i]) / HalfPeriod[i]) % 2U) == 0U;
            }
            LED_Write(i, on);
        }
    }
}