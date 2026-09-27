#include "init.h"


volatile uint8_t  led_enabled   = 1;     /* 1 - светодиод включен (мерцает), 0 - выключен */
volatile uint16_t blink_half_ms = 500;   /* полупериод мерцания, мс: меньше - чаще */

#define LED_NUM        2                 /* синий светодиод LD2 (PB7) */
#define DEBOUNCE_MS    10
#define LONG_MS        500               /* длительность до начала "длинного" нажатия */
#define REPEAT_MS      100               /* период повторения шага при удержании */

#define HALF_MIN_MS    20                /* самое частое мерцание (полупериод) */
#define HALF_MAX_MS    1500              /* самое редкое мерцание (полупериод) */

#define EV_NONE   0
#define EV_SHORT  1
#define EV_LONG   2                      /* срабатывает при удержании, затем повторяется */

typedef struct {
    uint8_t  cnt;        /* счётчик антидребезга */
    uint8_t  pressed;    /* устойчивое состояние */
    uint16_t hold;       /* сколько мс удерживается */
    uint16_t rep;        /* таймер повторов после длинного нажатия */
    uint8_t  long_done;  /* длинное нажатие началось */
} Button_t;

/* Вызывается раз в 1 мс. Короткое нажатие определяется при отпускании.
   Длинное: событие через LONG_MS удержания и далее каждые REPEAT_MS. */
static uint8_t Button_Update(Button_t *b, uint8_t raw)
{
    uint8_t ev = EV_NONE;

    if (raw) { if (b->cnt < DEBOUNCE_MS) b->cnt++; }
    else     { if (b->cnt > 0)           b->cnt--; }

    if (!b->pressed)
    {
        if (b->cnt >= DEBOUNCE_MS)
        {
            b->pressed = 1;
            b->hold = 0;
            b->rep = 0;
            b->long_done = 0;
        }
    }
    else
    {
        if (b->cnt == 0)                    /* кнопку отпустили */
        {
            b->pressed = 0;
            if (!b->long_done) ev = EV_SHORT;
        }
        else if (!b->long_done)
        {
            b->hold++;
            if (b->hold >= LONG_MS)
            {
                b->long_done = 1;
                b->rep = 0;
                ev = EV_LONG;
            }
        }
        else
        {
            b->rep++;
            if (b->rep >= REPEAT_MS)
            {
                b->rep = 0;
                ev = EV_LONG;
            }
        }
    }
    return ev;
}

int main(void)
{
    GPIO_Ini();
    LED_Set(LED_NUM, 0);

    Button_t btn1 = {0, 0, 0, 0, 0};
    Button_t btn2 = {0, 0, 0, 0, 0};

    uint8_t  out = 1;            /* текущее состояние светодиода (старт с включенного) */
    uint16_t blink_timer = 0;
    uint8_t  last = 0xFF;

    while (1)
    {
        /* ---------- Кнопка 1: короткое - включить (сразу мерцает), длинное - выключить ---------- */
        uint8_t e1 = Button_Update(&btn1, BTN1_PRESSED() ? 1 : 0);
        if (e1 == EV_SHORT)
        {
            led_enabled = 1;
            out = 1;
            blink_timer = 0;
        }
        else if (e1 == EV_LONG)
        {
            led_enabled = 0;
        }

        /* ---------- Кнопка 2: короткое - мерцание чаще, удержание - постепенно реже ---------- */
        uint8_t e2 = Button_Update(&btn2, BTN2_PRESSED() ? 1 : 0);
        if (e2 == EV_SHORT)
        {
            uint16_t h = (uint16_t)((blink_half_ms * 3UL) / 4UL);   /* чаще на ~33% */
            blink_half_ms = (h < HALF_MIN_MS) ? HALF_MIN_MS : h;
        }
        else if (e2 == EV_LONG)
        {
            uint16_t h = blink_half_ms + (blink_half_ms / 8) + 1;   /* реже на ~12% за шаг */
            blink_half_ms = (h > HALF_MAX_MS) ? HALF_MAX_MS : h;
        }

        /* ---------- Формирование выхода ---------- */
        uint8_t new_out;
        if (!led_enabled)
        {
            new_out = 0;
        }
        else
        {
            blink_timer++;
            if (blink_timer >= blink_half_ms)
            {
                blink_timer = 0;
                out ^= 1;
            }
            new_out = out;
        }

        if (new_out != last)
        {
            LED_Set(LED_NUM, new_out);
            last = new_out;
        }

        delay_ms(1);                            /* тик 1 мс */
    }
}