#include "init.h"

/**
 * @breif Настройка вывода PF13 c помощью прямого обращения к памяти
 */
void _GPIO_Config_Memory(void){
    *(uint32_t*)(0x40023800UL+0x30UL)|=0x20UL+0x10UL;//Тактирование
    *(uint32_t*)(0x40021400UL+0x00UL)|=0x4000000UL; //Настройка работы 13ого пина на Output
    *(uint32_t*)(0x40021400UL+0x04UL)=0x0UL; //OTYPER clear
    *(uint32_t*)(0x40021400UL+0x08UL)&=0x0UL;//настройка скорости для 13ого пина на среднюю
    *(uint32_t*)(0x40021400UL+0x18UL)|=0x20000000UL;//PF13 reset
}
/**
 * @breif Настройка вывод PF14 с помощью своих макросов
 */
void _GPIO_Config_Def(void){
    RCC_AHB1ENR|=GPIOFEN+GPIOEEN; //GBIOF and GBIOE clock enable
    GPIOF_MODER1|=GPIOF_MODEROUT14;
    GPIOF_BSRR1|=GPIOF_BSRRBR14;

}
/**
 * @breif Настройка вывода PF15 c помощью библиотек
 */
void _GPIO_Config_CMSIS(void){
    SET_BIT(RCC->AHB1ENR,RCC_AHB1ENR_GPIOFEN);
    SET_BIT(GPIOF->MODER,GPIO_MODER_MODE15_0);
    SET_BIT(GPIOF->BSRR,GPIO_BSRR_BR15);

}

