#include "it_handlers.h"

// Переменные для снятия осциллограмм в MCUViewer
uint8_t Led1_State = 0;
uint8_t Led2_State = 0;
uint8_t Led3_State = 0;
uint8_t Led4_State = 0;
uint8_t Led5_State = 0;
uint8_t Led6_State = 0;

uint8_t Mode          = 0; // 0 = Режим 1 (пары), 1 = Режим 2 (индивидуальное мерцание) 
uint8_t PairFreqIdx   = 0; // 0 -> 0.6 Гц, 1 -> 2.2 Гц, 2 -> 3.0 Гц 
uint8_t SelectedLed   = 0; // 0..5 -> LED1..LED6 */
uint8_t LedFreqIdx[6] = { 0, 0, 0, 0, 0, 0 }; // 0 -> 0.5 Гц, 1 -> 1.2 Гц, 2 -> 2.0 Гц

// переменные для MCUViewer (в случае необходимости проверки кнопок)
uint8_t  Debug_PB15      = 0;
uint8_t  Debug_PB12      = 0;
uint8_t  Debug_PC13      = 0;
uint32_t Debug_Btn2Count = 0;

/*вместо стандартного решения для реализации мерцания по истечению таймера я решил выбрать и реализовать
так называемый фазовый генератор. 
Фазовый генератор (аккумулятор) — это способ отсчёта времени по фиксированной шкале прогресса 
(от 0 до 10000), где частота регулируется не изменением длительности таймера,
а величиной шага, прибавляемого каждую миллисекунду.

В обычной реализации таймера в миллисекундах мы изменяем уставку таймера в миллисекундах
и при нажатии кнопки(то есть при изменении частоты мерцания) не можем просто так изменить эту уставку сразу
необходимо сначала дождаться окончания работы таймера(или сбросить его и перезаписать уставку), однако
такой способ вызывает небольшие задержки, а также сбои в мерцании. Это не является серьезной проблемой
 в рамках лабораторной работы, однако для избежания лишних задержек и упрощения кода был выбран именно
фазовый генератор в качестве варианта реализации таймера

объяснение выбора значения PHASE_MAX=10000:
1 с = 1000 мс
В варианте заданы дробные значения для частоты мерцания(0.5, 0.6, 1.2, 2.2). 
Для нейтрализации этих дробных значений выполнено масштабирование на 10 (до 10000)
Это действие позволяет сделать шаги приращения равными целым значениям (5, 6, 12, 20, 22, 30)
и избавиться от использования типа данных с плавающей точкой.
 
Шаги скорости для фазового генератора (период = 10000 усл. ед., шаг SysTick = 1 мс):
f = 0.6 Гц -> +6/мс (1666.7 мс);  f = 2.2 Гц -> +22/мс (454.5 мс);  f = 3.0 Гц -> +30/мс (333.3 мс)
f = 0.5 Гц -> +5/мс (2000.0 мс);  f = 1.2 Гц -> +12/мс (833.3 мс);  f = 2.0 Гц -> +20/мс (500.0 мс) */
#define PHASE_MAX           10000
#define PHASE_HALF          5000 
#define SEQ_DELAY_MS        500 // задержка последовательного включения светодиодов в режиме 2
#define DEBOUNCE_MS         40

const uint16_t PairSpeed[3] = { 6, 22, 30 }; 
const uint16_t LedSpeed[3]  = { 5, 12, 20 }; 

uint32_t PairPhase    = 0;
uint8_t  PairStep     = 0;
uint32_t Mode2TimerMs = 0;
uint32_t LedPhase[6]  = { 0, 0, 0, 0, 0, 0 };
//таймеры блокировки кнопок для антидребезга
uint16_t LockBtn1 = 0;
uint16_t LockBtn2 = 0;
uint16_t LockBtn3 = 0;

// Запись состояний светодиодов в регистры BSRR портов 
  void SyncLedsToHardware(void) {
    GPIOC->BSRR = (Led1_State ? GPIO_BSRR_BS6 : GPIO_BSRR_BR6)
                | (Led2_State ? GPIO_BSRR_BS7 : GPIO_BSRR_BR7);

    GPIOB->BSRR = (Led3_State ? GPIO_BSRR_BS5 : GPIO_BSRR_BR5)
                | (Led4_State ? GPIO_BSRR_BS3 : GPIO_BSRR_BR3)
                | (Led6_State ? GPIO_BSRR_BS4 : GPIO_BSRR_BR4);

    GPIOA->BSRR = (Led5_State ? GPIO_BSRR_BS4 : GPIO_BSRR_BR4);
}

// Установка состояния светодиода по индексу 0..5 
  void SetLedByIndex(uint8_t idx, uint8_t state) {
    switch (idx) {
        case 0: Led1_State = state; break;
        case 1: Led2_State = state; break;
        case 2: Led3_State = state; break;
        case 3: Led4_State = state; break;
        case 4: Led5_State = state; break;
        case 5: Led6_State = state; break;
        default: break;
    }
}

// Формирование картины пар для Режима 1: 1_6 -> 2_5 -> 3_4 и обратно 
  void RenderMode1Step(uint8_t step) {
    uint8_t level = (step < 3) ? (uint8_t)(step + 1) : (uint8_t)(5 - step); //level (1, 2, 3, 2, 1, 0) 
    Led1_State = Led6_State = (level >= 1) ? 1 : 0;
    Led2_State = Led5_State = (level >= 2) ? 1 : 0;
    Led3_State = Led4_State = (level >= 3) ? 1 : 0;
}

// Инициализация начального состояния при старте программы 
void App_Init(void) {
    Mode        = 0;
    PairFreqIdx = 0;
    PairStep    = 0;
    PairPhase   = 0;
    RenderMode1Step(0);
    SyncLedsToHardware();
}

// обработка нажатия Кнопки 1: переключение режимов (1 <-> 2) 
  void HandleBtn1(void) {
    Mode = (Mode == 0) ? 1 : 0;
    if (Mode == 0) {
        PairStep  = 0;
        PairPhase = 0;
        RenderMode1Step(0);
    } else {
        Mode2TimerMs = 0;
        for (uint8_t i = 0; i < 6; i++) {
            LedPhase[i] = 0;
            SetLedByIndex(i, 0); 
        }
    }
    SyncLedsToHardware();
}

//  обработка нажатия Кнопки 2: смена частоты без ожидания конца цикла 
  void HandleBtn2(void) {
    Debug_Btn2Count++;

    if (Mode == 0) {
        PairFreqIdx = (uint8_t)((PairFreqIdx + 1) % 3); 
        PairPhase   = 0;
        PairStep    = (uint8_t)((PairStep + 1) % 6);
        RenderMode1Step(PairStep);
        SyncLedsToHardware();
    } else {
        uint8_t idx = SelectedLed;
        LedFreqIdx[idx] = (uint8_t)((LedFreqIdx[idx] + 1) % 3);
        LedPhase[idx]   = 0;
        SetLedByIndex(idx, 1);
        SyncLedsToHardware();
    }
}

//  обработка нажатия Кнопки 3: выбор светодиода 1..6 в Режиме 2 
  void HandleBtn3(void) {
    if (Mode == 1) {
        SelectedLed = (uint8_t)((SelectedLed + 1) % 6);
    }
}

// Внешние прерывания кнопок: срабатывание по нажатию (0 для PB15/PB12 с Pull-Up, 1 для PC13 с Pull-Down) 
void EXTI15_10_IRQHandler(void) {
    if (EXTI->PR & EXTI_PR_PR15) {
        EXTI->PR = EXTI_PR_PR15;
        if (((GPIOB->IDR & (1 << 15)) == 0) && (LockBtn1 == 0)) {
            LockBtn1 = DEBOUNCE_MS;
            HandleBtn1();
        }
    }

    if (EXTI->PR & EXTI_PR_PR12) {
        EXTI->PR = EXTI_PR_PR12;
        if (((GPIOB->IDR & (1 << 12)) == 0) && (LockBtn2 == 0)) {
            LockBtn2 = DEBOUNCE_MS;
            HandleBtn2();
        }
    }

    if (EXTI->PR & EXTI_PR_PR13) {
        EXTI->PR = EXTI_PR_PR13;
        if (((GPIOC->IDR & (1 << 13)) != 0) && (LockBtn3 == 0)) {
            LockBtn3 = DEBOUNCE_MS;
            HandleBtn3();
        }
    }
}

// Прерывание системного таймера SysTick каждые 1 мс 
void SysTick_Handler(void) {
    

    Debug_PB15 = (GPIOB->IDR & (1 << 15)) ? 1 : 0;
    Debug_PB12 = (GPIOB->IDR & (1 << 12)) ? 1 : 0;
    Debug_PC13 = (GPIOC->IDR & (1 << 13)) ? 1 : 0;

    // обработка дребезга кнопок

    if (LockBtn1 > 0) LockBtn1--;
    if (LockBtn2 > 0) LockBtn2--;
    if (LockBtn3 > 0) LockBtn3--;

    // обработка мерцания

    if (Mode == 0) {
        PairPhase += PairSpeed[PairFreqIdx]; // прибавление приращения каждую 1мс
        if (PairPhase >= PHASE_MAX) {
            PairPhase -= PHASE_MAX; 
            PairStep = (uint8_t)((PairStep + 1) % 6);
            RenderMode1Step(PairStep);
        }
    } else {
        Mode2TimerMs++;
        for (uint8_t i = 0; i < 6;  i++) {
            if (Mode2TimerMs < ((uint32_t)i * SEQ_DELAY_MS)) {
                SetLedByIndex(i, 0);
            } else {
                LedPhase[i] += LedSpeed[LedFreqIdx[i]]; // прибавление приращения каждую 1мс
                if (LedPhase[i] >= PHASE_MAX) {
                    LedPhase[i] -= PHASE_MAX;
                }
                SetLedByIndex(i, (LedPhase[i] < PHASE_HALF) ? 1 : 0);
            }
        }
    }

    SyncLedsToHardware();
}
