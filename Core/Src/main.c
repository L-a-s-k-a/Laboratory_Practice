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
        uint32_t now = Tick_Get();

        if(Btn1Event_Take()){
            if(LedCount < LED_COUNT){
                LedStart[LedCount] = now;
                LedCount++;
            }
            else{
                LedCount = 0;
            }
        }

        if(Btn2ShortEvent_Take()){
            FreqIdx[SelLed] = (FreqIdx[SelLed] + 1) % FREQ_COUNT;
            LedStart[SelLed] = now;
        }

        if(Btn2HoldEvent_Take()){
            SelLed = (SelLed + 1) % LED_COUNT;
        }

        for(uint8_t i = 0; i < LED_COUNT; i++){
            uint16_t period = PeriodMs[FreqIdx[i]];
            if(i < LedCount && ((now - LedStart[i]) % period) < (period / 2)){
                LedState[i] = 1;
                LED_Set(i, 1);
            }
            else{
                LedState[i] = 0;
                LED_Set(i, 0);
            }
        }

        SelFreqIdx = FreqIdx[SelLed];
        SelFreqHz = FreqHz[FreqIdx[SelLed]];
        SelLedOut = LedState[SelLed];
    }
}
