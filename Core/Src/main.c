#include "init.h"

#define MODE_ON             0U      ///кнопка 1 включает светодиоды
#define MODE_OFF            1U      ///кнопка 1 выключает светодиоды

#define DEBOUNCE_MS         30UL    ///программное подавление дребезга
#define LONG_PRESS_MS       800UL   ///после какого времени нажатие считается длительным
#define REPEAT_MS           400UL   ///период повторов, пока кнопка удерживается

#define BLINK_MAX_LEVEL     5U      ///максимальный уровень частоты мерцания

///События кнопки
#define BTN_EVENT_NONE      0U
#define BTN_EVENT_SHORT     1U      ///короткое нажатие (событие при отпускании)
#define BTN_EVENT_LONG      2U      ///длительное нажатие (повторяется, пока кнопка удерживается)

uint8_t led_count = 0;              ///сколько светодиодов сейчас вкл
uint8_t btn_mode  = MODE_ON;        ///текущая функция кнопки 1

///Половина периода мерцания в мс для каждого уровня (уровень 0 - мерцания нет)
static const uint16_t blink_half_ms[BLINK_MAX_LEVEL + 1U] = { 0U, 1000U, 500U, 250U, 125U, 60U };

static uint8_t  blink_level = 0;    ///текущий уровень частоты мерцания
static uint8_t  blink_phase = 1;    ///1 - горящие светодиоды видны, 0 - погашены
static uint32_t blink_last  = 0;    ///время последнего переключения фазы

///Состояние одной кнопки
typedef struct
{
    uint8_t  (*read)(void);         ///функция чтения кнопки
    uint8_t  raw_last;              ///последнее "сырое" значение
    uint8_t  stable;                ///устойчивое (после антидребезга) значение
    uint8_t  long_done;             ///уже было сработано длительное нажатие
    uint32_t t_change;              ///время последнего изменения сырого значения
    uint32_t t_press;               ///время начала нажатия
    uint32_t t_repeat;              ///время последнего срабатывания длительного нажатия
} Button_t;

static Button_t btn1 = { BTN1_Pressed, 0U, 0U, 0U, 0U, 0U, 0U };
static Button_t btn2 = { BTN2_Pressed, 0U, 0U, 0U, 0U, 0U, 0U };

///Обработка кнопки без блокировки: антидребезг, короткое и длительное нажатие
static uint8_t Button_Update(Button_t *b, uint32_t now)
{
    uint8_t raw = b->read();

    if (raw != b->raw_last)                         ///значение изменилось - ждём стабилизации
    {
        b->raw_last = raw;
        b->t_change = now;
        return BTN_EVENT_NONE;
    }

    if ((raw != b->stable) && ((now - b->t_change) >= DEBOUNCE_MS))
    {
        b->stable = raw;
        if (raw)                                    ///кнопка нажата
        {
            b->t_press   = now;
            b->long_done = 0U;
        }
        else if (!b->long_done)                     ///отпущена без длительного нажатия
        {
            return BTN_EVENT_SHORT;
        }
        return BTN_EVENT_NONE;
    }

    if (b->stable)                                  ///кнопка удерживается
    {
        if (!b->long_done)
        {
            if ((now - b->t_press) >= LONG_PRESS_MS)
            {
                b->long_done = 1U;
                b->t_repeat  = now;
                return BTN_EVENT_LONG;
            }
        }
        else if ((now - b->t_repeat) >= REPEAT_MS)
        {
            b->t_repeat = now;
            return BTN_EVENT_LONG;
        }
    }
    return BTN_EVENT_NONE;
}

///Применить текущую фазу мерцания ко всем горящим светодиодам
static void Blink_Apply(void)
{
    uint8_t i;
    for (i = 0U; i < led_count; i++)
    {
        LED_Set(i, blink_phase);
    }
}

///Увеличить частоту мерцания горящих светодиодов
static void Blink_FreqUp(uint32_t now)
{
    if (blink_level < BLINK_MAX_LEVEL)
    {
        blink_level++;
        blink_last = now;
    }
}

///Уменьшить частоту мерцания горящих светодиодов (на нулевом уровне светят постоянно)
static void Blink_FreqDown(uint32_t now)
{
    if (blink_level > 0U)
    {
        blink_level--;
        blink_last = now;
    }
}

///Периодическое обновление мерцания
static void Blink_Update(uint32_t now)
{
    if (blink_level == 0U)                          ///мерцание выключено - светим постоянно
    {
        if (!blink_phase)
        {
            blink_phase = 1U;
            Blink_Apply();
        }
        return;
    }

    if ((now - blink_last) >= blink_half_ms[blink_level])
    {
        blink_last  = now;
        blink_phase = blink_phase ? 0U : 1U;
        Blink_Apply();
    }
}

int main(void)
{
    uint8_t  ev;
    uint32_t now;

    GPIO_Ini();

    while (1)
    {
        now = Millis();

        ///Кнопка 1 (PG0)
        ev = Button_Update(&btn1, now);
        if (ev == BTN_EVENT_SHORT)
        {
            if (btn_mode == MODE_ON)
            {
                if (led_count < LED_COUNT)          ///все включены - процесс остановлен
                {
                    LED_Set(led_count, blink_phase);
                    led_count++;
                }
            }
            else
            {
                if (led_count > 0U)                 ///все выключены - процесс остановлен
                {
                    led_count--;
                    LED_Set(led_count, LED_OFF);
                }
            }
        }
        else if (ev == BTN_EVENT_LONG)
        {
            Blink_FreqUp(now);                      ///долгое нажатие PG0 - частота мерцания растёт
        }

        ///Кнопка 2 (PC13)
        ev = Button_Update(&btn2, now);
        if (ev == BTN_EVENT_SHORT)
        {
            btn_mode = (btn_mode == MODE_ON) ? MODE_OFF : MODE_ON;
        }
        else if (ev == BTN_EVENT_LONG)
        {
            Blink_FreqDown(now);                    ///долгое нажатие PC13 - частота мерцания падает
        }

        Blink_Update(now);
    }
}