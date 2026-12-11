#include <init.h>
#include <it_handlers.h>

#define FREQ_COUNT 3

const uint16_t PeriodMs[FREQ_COUNT] = {3333, 1000, 625};
const float FreqHz[FREQ_COUNT] = {0.3f, 1.0f, 1.6f};

volatile uint8_t  LedState[LED_COUNT];
volatile uint8_t  FreqIdx[LED_COUNT];
volatile uint32_t LedStart[LED_COUNT];
volatile uint8_t  LedCount;
volatile uint8_t  SelLed;

volatile uint8_t  SelFreqIdx;
volatile float    SelFreqHz;
volatile uint8_t  SelLedOut;

int main(void)
{
    RCC_Ini();
    GPIO_Ini();
    SysTick_Init();
    EXTI_ITR_Ini();

    while(1){
        if(Btn1Event){
            Btn1Event = 0;
            if(LedCount < LED_COUNT){
                LedStart[LedCount] = Tick;
                LedCount++;
            }
            else{
                LedCount = 0;
            }
        }

        if(Btn2ShortEvent){
            Btn2ShortEvent = 0;
            FreqIdx[SelLed] = (FreqIdx[SelLed] + 1) % FREQ_COUNT;
            LedStart[SelLed] = Tick;
        }

        if(Btn2HoldEvent){
            Btn2HoldEvent = 0;
            SelLed = (SelLed + 1) % LED_COUNT;
        }

        for(uint8_t i = 0; i < LED_COUNT; i++){
            uint16_t period = PeriodMs[FreqIdx[i]];
            if(i < LedCount && ((Tick - LedStart[i]) % period) < (period / 2)){
                LedState[i] = 1;
                SET_BIT(LedPort[i]->BSRR, 1U << LedPin[i]);
            }
            else{
                LedState[i] = 0;
                SET_BIT(LedPort[i]->BSRR, 1U << (LedPin[i] + 16));
            }
        }

        SelFreqIdx = FreqIdx[SelLed];
        SelFreqHz = FreqHz[FreqIdx[SelLed]];
        SelLedOut = LedState[SelLed];
    }
}
