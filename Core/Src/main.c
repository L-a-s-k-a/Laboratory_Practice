#include "init.h"

int main(void){
    //
    _GPIO_Config_Def();
    _GPIO_Config_CMSIS();
    _GPIO_Config_Memory();
    uint32_t redon=0x2000UL;
    uint32_t redoff=0x20000000UL;
    uint32_t greenon=0x4000UL;
    uint32_t greenoff=0x40000000UL;
    uint32_t blueon=0x8000UL;
    uint32_t blueoff=0x80000000UL;
    uint32_t whiteon=0x0UL;
    uint32_t whiteoff=0x0UL;
    uint32_t statebefore=0x0UL;
    uint32_t stateafter=0x0UL;
while(1){
    if ((GPIOE_IDR1 & 0x400UL)!=0){ //PE10
            GPIOF_BSRR1=redon;// PF13 set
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
    stateafter = (GPIOE_IDR1 & 0x2000UL);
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