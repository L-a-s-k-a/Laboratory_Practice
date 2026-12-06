/*
в файле представлены 4 версии кода: с использованием cmsis, с макросами,
 без использования cmsis и макросов, а также версия кода для доп задания
 основной(раскоментированной) выбрана версия с cmsis, все остальные версии закоментированы

 init.c и init.h файлы для версий доп. задания и cmsis совпадают полностью

 также версии main.c для версий cmsis, с макросами и для версии без макросов и cmsis реализация
 файла main.c идентична

 функция для доп задания реализованы в main.h
 */


 /* Распиновка для доп задания: 
   LED1 = PA4 (CN7-17), LED2 = PA5 (CN7-10), LED3 = PA6 (CN7-12), LED4 = PA7 (CN7-14)
   BTN1 = PB3 (CN7-15), BTN2 = PB4 (CN7-19); кнопки на GND, активный уровень 0 
  
   для остальных версий распиновка аналогична,  но LED1 подключается к PB3
 */


 /*
 Вариант 7:
    Собрать схему с включением 4-х светодиодов и 2-х кнопок.
    К одному порту подключены кнопка и светодиод параллельно.
    1) Включает светодиоды поочередно, в случае включения всех
    светодиодов процесс начинается сначала.
    2) Каждое 5-е нажатие меняет режим работы порта 1-ой кнопки.
    Соответственно включает и выключает отдельный светодиод, подключенный
    к тому же порту, что и эта кнопка

    Вариант доп. задания:
    1. теперь параллельный порт удаляется, то есть LED1 и BTN1 теперь отдельно. 
    2.у кнопок теперь будут другие функции:

    1 функция кнопок- короткое нажатие.
    BTN1 коротким нажатием включает светодиоды, с каждым нажатием +1 светодиод
    (от LED1 до LED4), при достижении светодиода4 последующие нажатия на 
    BTN1 ничего не делают, то есть нажатия не цикличны, а только до заполнения ряда светодидов
    короткое нажатие BTN2 соответственно отключает светодиоды поочередно с 
    каждым нажатием, при достижении 0 горящих светодиодов нажатия на кнопку 
    также ничего не будут делать

    2 функция кнопок -длинное нажатие
    BTN1 при длинном нажатии повышает яркость всех 4 светодиодов одновременно
    BTN2 при длинном нажатии понижает яркость всех 4 светодиодов одновременно
 */


//версия cmsis
#include "init.h"

// Перевод общего пина PB3 в режим входа с pull-up (работа как кнопка 1)
static void shared_as_input(void) {
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODE3);      // 00 = вход 
    SET_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_0);      // 01 = pull-up
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_1);
}

// Перевод общего пина PB3 в режим выхода push-pull (работа как светодиод 1) 
static void shared_as_output(void) {
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODE3);
    SET_BIT(GPIOB->MODER, GPIO_MODER_MODE3_0);      // 01 = выход 
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_0);    //подтяжка не нужна 
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD3_1);
}

void GPIO_Ini(void) {
    // Тактирование портов A и B 
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN);

    // LED2 (PA5), LED3 (PA6), LED4 (PA7) — выходы
    SET_BIT(GPIOA->MODER, GPIO_MODER_MODE5_0);
    SET_BIT(GPIOA->MODER, GPIO_MODER_MODE6_0);
    SET_BIT(GPIOA->MODER, GPIO_MODER_MODE7_0);

    // BTN2 (PB4) — вход с pull-up 
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODE4);
    SET_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD4_0);
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD4_1);

    // PB3 на старте — кнопка 1 (вход с pull-up), светодиод 1 погашен 
    shared_as_input();
}

void led_on(uint8_t num) {
    switch (num) {
    case 1:  shared_as_output();
             WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BS3);  break;
    case 2:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS5);  break;
    case 3:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS6);  break;
    case 4:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BS7);  break;
    default: break;
    }
}

void led_off(uint8_t num) {
    switch (num) {
    case 1:  WRITE_REG(GPIOB->BSRR, GPIO_BSRR_BR3);
             shared_as_input();                      break;
    case 2:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BR5);  break;
    case 3:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BR6);  break;
    case 4:  WRITE_REG(GPIOA->BSRR, GPIO_BSRR_BR7);  break;
    default: break;
    }
}

uint8_t btn_pressed(uint8_t num) {
    if (num == 1) {
        // Пока PB3 настроен на выход, кнопка 1 физически недоступна 
        if (READ_BIT(GPIOB->MODER, GPIO_MODER_MODE3) != 0) {
            return 0;
        }
        // Нажатие прижимает пин к земле: активный уровень 0 
        return (READ_BIT(GPIOB->IDR, GPIO_IDR_ID3) == 0) ? 1 : 0;
    }
    if (num == 2) {
        return (READ_BIT(GPIOB->IDR, GPIO_IDR_ID4) == 0) ? 1 : 0;
    }
    return 0;
}

void delay_ms(uint32_t ms) {
    while (ms--) {
        uint32_t tick = 16000;   // ~1 мс на 16 МГц (HSI) 
        while (tick--) { }
    }
}

///////////////////////////////////////////////////
// версия с макросами
// сигнатуры и реализации функций макросов представлены в init.h
///////////////////////////////////////////////////

/*
#include "init.h"

// PB3 -> вход с pull-up (режим кнопки 1) 
void shared_as_input(void) {
    BIT_CLR(GPIOB_MODER_REG, MODER3_FIELD);     // 00 = вход 
    BIT_CLR(GPIOB_PUPDR_REG, PUPDR3_FIELD);
    BIT_SET(GPIOB_PUPDR_REG, PUPDR3_UP);        // 01 = pull-up 
}

// PB3 -> выход push-pull без подтяжки (режим светодиода 1)
void shared_as_output(void) {
    BIT_CLR(GPIOB_MODER_REG, MODER3_FIELD);
    BIT_SET(GPIOB_MODER_REG, MODER3_OUT);       // 01 = выход 
    BIT_CLR(GPIOB_PUPDR_REG, PUPDR3_FIELD);     // подтяжка не нужна
}

void GPIO_Ini(void) {
    // Тактирование портов A и B 
    BIT_SET(RCC_AHB1ENR_REG, RCC_GPIOA_EN | RCC_GPIOB_EN);

    // LED2 (PA5), LED3 (PA6), LED4 (PA7) — выходы
    BIT_SET(GPIOA_MODER_REG, MODER5_OUT | MODER6_OUT | MODER7_OUT);

    // BTN2 (PB4) — вход с pull-up
    BIT_CLR(GPIOB_MODER_REG, MODER4_FIELD);
    BIT_CLR(GPIOB_PUPDR_REG, PUPDR4_FIELD);
    BIT_SET(GPIOB_PUPDR_REG, PUPDR4_UP);

    // PB3 на старте — кнопка 1, светодиод 1 погашен
    shared_as_input();
}

void led_on(uint8_t num) {
    switch (num) {
    case 1:  shared_as_output();
             REG_WRITE(GPIOB_BSRR_REG, BSRR3_SET);  break;
    case 2:  REG_WRITE(GPIOA_BSRR_REG, BSRR5_SET);  break;
    case 3:  REG_WRITE(GPIOA_BSRR_REG, BSRR6_SET);  break;
    case 4:  REG_WRITE(GPIOA_BSRR_REG, BSRR7_SET);  break;
    default: break;
    }
}

void led_off(uint8_t num) {
    switch (num) {
    case 1:  REG_WRITE(GPIOB_BSRR_REG, BSRR3_RESET);
             shared_as_input();                       break;
    case 2:  REG_WRITE(GPIOA_BSRR_REG, BSRR5_RESET);  break;
    case 3:  REG_WRITE(GPIOA_BSRR_REG, BSRR6_RESET);  break;
    case 4:  REG_WRITE(GPIOA_BSRR_REG, BSRR7_RESET);  break;
    default: break;
    }
}

uint8_t btn_pressed(uint8_t num) {
    if (num == 1) {
        // Пока PB3 настроен на выход, кнопка 1 физически недоступна
        if (BIT_READ(GPIOB_MODER_REG, MODER3_FIELD) != 0) {
            return 0;
        }
        // Нажатие прижимает пин к земле: активный уровень 0 
        return (BIT_READ(GPIOB_IDR_REG, IDR3_BIT) == 0) ? 1 : 0;
    }
    if (num == 2) {
        return (BIT_READ(GPIOB_IDR_REG, IDR4_BIT) == 0) ? 1 : 0;
    }
    return 0;
}

void delay_ms(uint32_t ms) {
    while (ms--) {
        uint32_t tick = 16000;    //~1 мс на 16 МГц (HSI)
        while (tick--) { }
    }
}
*/


///////////////////////////////////////////////////
// версия без использования cmsis и макросов
// сигнатуры и реализации функций макросов представлены в init.h
///////////////////////////////////////////////////

/*

#include "init.h"

// PB3 -> вход с pull-up (режим кнопки 1): поле пинов 3 = биты 7:6
static void shared_as_input(void) {
    GPIOB_MODER &= ~(3 << 6);
    GPIOB_PUPDR &= ~(3 << 6);
    GPIOB_PUPDR |=  (1 << 6);          // 01 = pull-up 
}

// PB3 -> выход push-pull без подтяжки (режим светодиода 1)
static void shared_as_output(void) {
    GPIOB_MODER &= ~(3 << 6);
    GPIOB_MODER |=  (1 << 6);          // 01 = выход
    GPIOB_PUPDR &= ~(3 << 6);          // 00 = без PU/PD


void GPIO_Ini(void) {
    // Тактирование GPIOA (бит 0) и GPIOB (бит 1) одной операцией
    RCC_AHB1ENR |= (1 << 0) | (1 << 1);

    // LED2 (PA5), LED3 (PA6), LED4 (PA7) — выходы: поля 11:10, 13:12, 15:14 
    GPIOA_MODER &= ~((3 << 10) | (3 << 12) | (3 << 14));
    GPIOA_MODER |=  ((1 << 10) | (1 << 12) | (1 << 14));

    // BTN2 (PB4) — вход с pull-up: поле 9:8 
    GPIOB_MODER &= ~(3 << 8);
    GPIOB_PUPDR &= ~(3 << 8);
    GPIOB_PUPDR |=  (1 << 8);

    // PB3 на старте — кнопка 1, светодиод 1 погашен
    shared_as_input();
}

void led_on(uint8_t num) {
    switch (num) {
    case 1:  shared_as_output();
             GPIOB_BSRR = (1 << 3);            break;
    case 2:  GPIOA_BSRR = (1 << 5);            break;
    case 3:  GPIOA_BSRR = (1 << 6);            break;
    case 4:  GPIOA_BSRR = (1 << 7);            break;
    default: break;
    }
}

void led_off(uint8_t num) {
    switch (num) {
    case 1:  GPIOB_BSRR = (1 << (3 + 16));     // bit reset 
             shared_as_input();                 break;
    case 2:  GPIOA_BSRR = (1 << (5 + 16));     break;
    case 3:  GPIOA_BSRR = (1 << (6 + 16));     break;
    case 4:  GPIOA_BSRR = (1 << (7 + 16));     break;
    default: break;
    }
}

uint8_t btn_pressed(uint8_t num) {
    if (num == 1) {
        // Пока PB3 настроен на выход, кнопка 1 физически недоступна
        if ((GPIOB_MODER & (3 << 6)) != 0) {
            return 0;
        }
        // Нажатие прижимает пин к земле: активный уровень 0 
        if ((GPIOB_IDR & (1 << 3)) == 0) {
            return 1;
        }
        return 0;
    }
    if (num == 2) {
        if ((GPIOB_IDR & (1 << 4)) == 0) {
            return 1;
        }
    }
    return 0;
}

void delay_ms(uint32_t ms) {
    while (ms--) {
        uint32_t tick = 16000;   // ~1 мс на 16 МГц (HSI) 
        while (tick--) { }
    }
}
*/