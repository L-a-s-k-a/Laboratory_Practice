#include "init.h"
#include "it_handler.h"

int main(void)
{
    hardware_init();
    logic_init();
    timers_start();
    while (1) {
        __asm volatile ("nop" ::: "memory");
    }
}
