#include "init.h"

    // PF13 (D7), PF12 (D8), PF15 (D2) - светодиоды
    // PE11 (D5) кнопка , PF14 (D4) - кнопка + диод параллельно
    // настройка с использованием прямого доступа к регистрам
void GPIOF_INI(void){
    *(uint32_t*)(0x40023800UL + 0x30UL) |= 0x20UL; // включаем тактирование порта GPIOF

    *(uint32_t*)(0x40021400UL + 0x00UL) &= ~0x8A000000UL; // сбрасываем биты MODER для PF13, PF12, PF15
    *(uint32_t*)(0x40021400UL + 0x00UL) |= (0x4000000UL + 0x1000000 + 0x40000000UL); // настраиваем PF13, PF12, PF15 как выход
    *(uint32_t*)(0x40021400UL + 0x04UL) &= ~0xB000UL; // настраеваем биты OTYPER для PF13, PF12, PF15 на push pull
    *(uint32_t*)(0x40021400UL + 0x08UL) &= ~0xCF000000UL; // настраиваем биты OSPEEDR для PF13, PF12, PF15 на низкую скорость
    *(uint32_t*)(0x40021400UL + 0x0CUL) &= ~0xCF000000UL; // отключаем подтяжки для PF13, PF12, PF15
}

void GPIOE_PE11(void){
    MY_RCC_AHB1ENR |= MY_RCC_AHB1ENR_GPIOEEN; // включаем тактирование порта GPIOE
    MY_GPIOE_MODER &= MY_GPIOE_MODER_INP11; // настраиваем PE11 как вход

    MY_CLEAR_BIT(MY_GPIOE_PUPDR, MY_GPIOE_PUPDR_PU11_CLEAR); // очищаем биты подтяжки для PE11
    MY_SET_BIT(MY_GPIOE_PUPDR, MY_GPIOE_PUPDR_PU11); // включаем подтяжку к питанию для PE11 

}


void GPIO_Ini(void){

    // настраиваем PF14 как вход
    CLEAR_BIT(GPIOF->MODER, GPIO_MODER_MODE14_0 | GPIO_MODER_MODE14_1);

    // включаем Pull-up для кнопки PF14
    CLEAR_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPDR14_1);
    SET_BIT(GPIOF->PUPDR, GPIO_PUPDR_PUPDR14_0);
}