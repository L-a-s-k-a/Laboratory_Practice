#include "init.h"
#include "it_handlers.h"

// Основные переменные состояния
volatile uint8_t ActiveLedsCount = 0; // Сколько светодиодов включено (0..6)
volatile uint8_t SelectedLed = 1;     // Номер настраиваемого светодиода (1..6)
volatile uint8_t LedFreqMode[6] = {0, 0, 0, 0, 0, 0}; // Режим частоты каждого светодиода (0: 0.3 Гц, 1: 1 Гц, 2: 1.6 Гц)
volatile uint8_t LedState[6] = {0, 0, 0, 0, 0, 0};    // Текущее состояние (горит/погашен)

// Отдельные переменные для STMViewer
volatile uint8_t Led1_State = 0, Led2_State = 0, Led3_State = 0;
volatile uint8_t Led4_State = 0, Led5_State = 0, Led6_State = 0;

volatile uint8_t Led1_Freq_x10 = 3, Led2_Freq_x10 = 3, Led3_Freq_x10 = 3;
volatile uint8_t Led4_Freq_x10 = 3, Led5_Freq_x10 = 3, Led6_Freq_x10 = 3;

volatile uint16_t GlobalTickCount = 0;
volatile uint8_t Btn1Count = 0;
volatile uint8_t Btn2ShortCount = 0;
volatile uint8_t Btn2HoldCount = 0;
volatile uint8_t Btn2Pressed = 0;
volatile uint16_t Btn2HoldTick = 0;

int main(void)
{
    GPIO_Ini();     // Настройка портов ввода-вывода
    RCC_Ini();      // Настройка тактирования на 180 МГц
    EXTI_ITR_Ini(); // Настройка внешних прерываний для кнопок
    SysTick_Init(); // Настройка системного таймера на 1 мс

    while (1)
    {
        // Светодиод 1 PB0
        if (LedState[0]) SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS0);
        else             SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR0);

        // Светодиод 2 PB7
        if (LedState[1]) SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS7);
        else             SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR7);

        // Светодиод 3 PB14
        if (LedState[2]) SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS14);
        else             SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR14);

        // Светодиод 4 PB8
        if (LedState[3]) SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS8);
        else             SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR8);

        // Светодиод 5 PB9
        if (LedState[4]) SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS9);
        else             SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR9);

        // Светодиод 6 PB10
        if (LedState[5]) SET_BIT(GPIOB->BSRR, GPIO_BSRR_BS10);
        else             SET_BIT(GPIOB->BSRR, GPIO_BSRR_BR10);
    }
}