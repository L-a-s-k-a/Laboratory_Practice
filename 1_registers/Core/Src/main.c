#include "init.h"      /* подключаем наши функции: GPIO_Ini, LEDs_Show, Btn1_Pressed ... */

volatile uint8_t group_size = 1;   /* сколько светодиодов включаем за одно нажатие (1..6) */
volatile uint8_t leds_on    = 0;   /* сколько светодиодов горит сейчас (0..6)             */

/* ---------- Настройки ---------- */
#define DEBOUNCE_MS   20     /* защита от "дребезга" кнопки: состояние должно держаться 20 мс */
#define PREVIEW_MS    400    /* сколько мс показывать выбранный размер порции после кнопки 1  */

static uint8_t same_ms[3];   /* сколько мс подряд кнопка показывает НОВОЕ состояние */
static uint8_t state[3];     /* какое состояние кнопки мы считаем настоящим: 1 - нажата, 0 - нет */

static uint8_t Button_Event(uint8_t n, uint8_t raw)
{
    if (raw == state[n])            /* видим то же, что и раньше */
    {
        same_ms[n] = 0;             /* сбрасываем счётчик */
        return 0;
    }

    same_ms[n]++;                   /* видим другое - считаем миллисекунды */

    if (same_ms[n] >= DEBOUNCE_MS)  /* держится достаточно долго - это не дребезг */
    {
        state[n]   = raw;           /* запоминаем новое состояние */
        same_ms[n] = 0;
        return raw;                 /* вернёт 1, если кнопку нажали; 0, если отпустили */
    }
    return 0;
}

int main(void)
{
    uint16_t preview_timer = 0;     /* сколько ещё мс показывать выбранный размер порции */

    GPIO_Ini();                     /* настроили ножки микроконтроллера (см. init.c) */
    LEDs_Show(0);                   /* сначала все светодиоды выключены */

    /* Бесконечный цикл: микроконтроллер крутится в нём, пока включено питание. */
    while (1)
    {
        /* ===== КНОПКА 1: выбираем размер порции ===== */
        if (Button_Event(1, Btn1_Pressed()))
        {
            group_size = group_size + 1;
            if (group_size > LED_COUNT)         /* дошли до конца - начинаем с 1 */
            {
                group_size = 1;
            }
            preview_timer = PREVIEW_MS;         /* на 0,4 с покажем выбранное число */
        }

        /* ===== КНОПКА 2: включаем следующую порцию ===== */
        if (Button_Event(2, Btn2_Pressed()))
        {
            if (leds_on >= LED_COUNT)           /* уже горят все - гасим */
            {
                leds_on = 0;
            }
            else                                /* иначе добавляем порцию */
            {
                leds_on = leds_on + group_size;
                if (leds_on > LED_COUNT)        /* больше 6 не бывает */
                {
                    leds_on = LED_COUNT;
                }
            }
            preview_timer = 0;                  /* сразу показываем результат */
        }

        /* ===== ВЫВОД НА СВЕТОДИОДЫ ===== */
        if (preview_timer > 0)
        {
            LEDs_Show(group_size);              /* пока идёт показ - светятся group_size штук */
            preview_timer = preview_timer - 1;
        }
        else
        {
            LEDs_Show(leds_on);                 /* обычный режим - светятся leds_on штук */
        }

        delay_ms(1);                            /* пауза 1 мс: один оборот цикла = 1 мс */
    }
}
