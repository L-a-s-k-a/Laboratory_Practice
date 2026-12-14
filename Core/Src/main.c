#include "init.h"
#include "it_handlers.h"

int main(void) {
    SystemClock_Config();
    GPIO_Config();
    EXTI_Config();
    SysTick_Config_1ms();

    App_Init();

    while (1) {
       
    }
}
