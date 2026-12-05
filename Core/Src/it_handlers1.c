#include "it_handlers1.h"

volatile uint32_t SysTickMs = 0;
volatile uint8_t  BtnEvent  = BTN_EVENT_NONE;
volatile uint8_t  BtnState  = 0;      // 0 - отпущена, 1 - нажата

static volatile uint8_t  BtnEdgeFlag  = 0;
static volatile uint32_t BtnEdgeTime  = 0;
static uint32_t          BtnPressTime = 0;

// Флаг, чтобы событие 4 секунд сработало только ОДИН РАЗ за одно нажатие
volatile uint8_t BtnHold4S_Triggered = 0;

// Отладочная переменная для STMViewer
volatile uint32_t Debug_Btn_HoldDuration = 0;

void EXTI15_10_IRQHandler(void)
{
    if (READ_BIT(EXTI->PR, EXTI_PR_PR13)) {
        SET_BIT(EXTI->PR, EXTI_PR_PR13);
        BtnEdgeTime = SysTickMs;
        BtnEdgeFlag = 1;
    }
}

void SysTick_Handler(void)
{
    SysTickMs++;

    // 1. Обработка фронтов и антидребезга
    if (BtnEdgeFlag && (SysTickMs - BtnEdgeTime >= DEBOUNCE_MS)) {
        BtnEdgeFlag = 0;
        uint8_t level = READ_BIT(GPIOC->IDR, GPIO_IDR_ID13) ? 1U : 0U;

        if (level != BtnState) {
            BtnState = level;

            if (level) { // Кнопка ТОЛЬКО ЧТО нажата
                BtnPressTime = SysTickMs;
                BtnHold4S_Triggered = 0; // Сбрасываем флаг для нового нажатия
            } else {     // Кнопка отпущена
                uint32_t duration = SysTickMs - BtnPressTime;
                Debug_Btn_HoldDuration = duration; // Сохраняем итоговое время для STMViewer

                // Если событие 4с еще не было сгенерировано, определяем событие по длительности
                if (!BtnHold4S_Triggered) {
                    if (duration >= HOLD_2S_MS) {
                        BtnEvent = BTN_EVENT_HOLD_2S;
                    } else {
                        BtnEvent = BTN_EVENT_SHORT;
                    }
                }
                // Если BtnHold4S_Triggered == 1, BtnEvent уже установлен в HOLD_4S, ничего не меняем
            }
        }
    }

    // 2. Проверка удержания 4 секунды в реальном времени (пока кнопка физически нажата)
    if (BtnState == 1) {
        if ((SysTickMs - BtnPressTime >= HOLD_4S_MS) && !BtnHold4S_Triggered) {
            BtnEvent = BTN_EVENT_HOLD_4S;
            BtnHold4S_Triggered = 1; // Блокируем повторное срабатывание каждую миллисекунду
        }
    }
}