#include "init.h"
//#include "initMAKROS.h"
//#include "initCMSIS.h"

int main(void)
{
    GPIO_Ini();

    uint8_t count = 1;
    bool    flag  = false;

    while (1)
    {
        Poll(&flag);
        Step(&count, &flag);
    }
}