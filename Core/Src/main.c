#include "init.h"

#define RED_ON GPIO_BSRR_BS13

int main(void){
    RCC->AHB1ENR |= RCC_AHB1ENR_GPIOEEN | RCC_AHB1ENR_GPIOFEN;
    GPIOE->MODER &= ~GPIO_MODER_MODE10;
    GPIOE->PUPDR |= GPIO_PUPDR_PUPD10_1;
    GPIOE->PUPDR |= GPIO_PUPDR_PUPD11_1;
    GPIOE->PUPDR |= GPIO_PUPDR_PUPD12_1;
    GPIOE->PUPDR |= GPIO_PUPDR_PUPD13_1;
    // GPIOF->MODER |= GPIO_MODER_MODE13_0;
    // GPIOF->BSRR |= GPIO_BSRR_BR13;

    // _GPIO_Config_Inputs();
    _GPIO_Config_Memory();
    _GPIO_Config_Def();
    _GPIO_Config_CMSIS();

    uint32_t redon=0x2000UL;
    uint32_t redoff=0x20000000UL;
    uint32_t greenon=0x4000UL;
    uint32_t greenoff=0x40000000UL;
    uint32_t blueon=0x8000UL;
    uint32_t blueoff=0x80000000UL;
    uint32_t whiteon=0x0UL;
    uint32_t whiteoff=0x0UL;
    uint32_t statebefore = (GPIOE_IDR1 & 0x2000UL) ? 1 : 0;
    uint32_t stateafter=0x0UL;
while(1){
    // if((GPIOE->IDR & GPIO_IDR_ID10) == 0) GPIOF->BSRR |= GPIO_BSRR_BS13;
    // else                                  GPIOF->BSRR |= GPIO_BSRR_BR13;
    if ((GPIOE_IDR1 & 0x400UL) != 0){ //PE10
            GPIOF_BSRR1=redon;// PF13 set
            //GPIOF->BSRR |= GPIO_BSRR_BS13;
    }
    else{
        GPIOF_BSRR1=redoff;// Reset PF13

    }
    if ((GPIOE_IDR1 & 0x800UL)!=0){//PE11
            GPIOF_BSRR1=greenon;// PF14 set
    }
    else{
        GPIOF_BSRR1=greenoff;// Reset PF14

    }
    if ((GPIOE_IDR1 & 0x1000UL)!=0){//PE12
            GPIOF_BSRR1=blueon;// PF15 set
    }
    else{
        GPIOF_BSRR1=blueoff;// Reset PF15

    }

    stateafter = (GPIOE_IDR1 & 0x2000UL) ? 1 : 0;//PE13
    if ((stateafter && !statebefore)!=0) {
        whiteon=redon;
        whiteoff=redoff;
        redon=blueon;
        redoff=blueoff;
        blueon=greenon;
        blueoff=greenoff;
        greenon=whiteon;
        greenoff=whiteoff;
    }
    statebefore = stateafter;
}
    
    
}