#include "it_handlers.h"

volatile uint32_t Tick;
volatile uint8_t  Btn1Event;
volatile uint8_t  Btn2Raw;
volatile uint8_t  Btn2ShortEvent;
volatile uint8_t  Btn2HoldEvent;

static uint32_t Btn1Tick;
static uint8_t  Btn2Level;
static uint8_t  Btn2Debounce;
static uint8_t  Btn2Pressed;
static uint8_t  Btn2Hold;
static uint32_t Btn2PressTick;

uint32_t Tick_Get(void)
{
    return Tick;
}

uint8_t Btn1Event_Take(void)
{
    uint8_t event = Btn1Event;
    Btn1Event = 0;
    return event;
}

uint8_t Btn2ShortEvent_Take(void)
{
    uint8_t event = Btn2ShortEvent;
    Btn2ShortEvent = 0;
    return event;
}

uint8_t Btn2HoldEvent_Take(void)
{
    uint8_t event = Btn2HoldEvent;
    Btn2HoldEvent = 0;
    return event;
}

void SysTick_Handler(void)
{
    Tick++;

    uint8_t raw = READ_BIT(GPIOE->IDR, GPIO_IDR_ID9) ? 0 : 1;
    Btn2Raw = raw;

    if(raw != Btn2Level){
        if(++Btn2Debounce >= DELAY_BUTTON_FILTER){
            Btn2Debounce = 0;
            Btn2Level = raw;
            if(raw){
                Btn2Pressed = 1;
                Btn2Hold = 0;
                Btn2PressTick = Tick;
            }
            else{
                Btn2Pressed = 0;
                if(!Btn2Hold) Btn2ShortEvent = 1;
                Btn2Hold = 0;
            }
        }
    }
    else{
        Btn2Debounce = 0;
    }

    if(Btn2Pressed && !Btn2Hold && (Tick - Btn2PressTick >= BTN2_HOLD_TIME)){
        Btn2Hold = 1;
        Btn2HoldEvent = 1;
    }
}

void EXTI15_10_IRQHandler(void)
{
    SET_BIT(EXTI->PR, EXTI_PR_PR13);
    if((Tick - Btn1Tick) >= DELAY_BUTTON_FILTER){
        if(READ_BIT(GPIOC->IDR, GPIO_IDR_ID13)) Btn1Event = 1;
    }
    Btn1Tick = Tick;
}
