#include "periph.h"
#include "init.h"
#include "it_handlers.h"

/* ============================================================================
 * Светодиоды
 * ============================================================================ */
void LED_On(uint32_t pin) {
    LED_PORT->BSRR = (1U << pin);
}

void LED_Off(uint32_t pin) {
    LED_PORT->BSRR = (1U << (pin + 16U));
}

void LED_Toggle(uint32_t pin) {
    LED_PORT->ODR ^= (1U << pin);
}

void LED_AllOff(void) {
    LED_PORT->BSRR = (1U << (LED_GREEN_PIN + 16U))  |
                     (1U << (LED_ORANGE_PIN + 16U)) |
                     (1U << (LED_RED_PIN + 16U))    |
                     (1U << (LED_BLUE_PIN + 16U));
}

/* ============================================================================
 * Блокирующая задержка (использовать только на старте/в тестах)
 * ============================================================================ */
void Delay_ms(uint32_t ms) {
    uint32_t start = sys_ms;
    while ((sys_ms - start) < ms);
}

/* ============================================================================
 * Кнопки (сырое чтение без антидребезга — его добавим на Этапе 4)
 * ============================================================================ */
uint8_t Button_User_Raw(void) {
    return (BTN_USER_PORT->IDR & (1U << BTN_USER_PIN)) ? 1U : 0U;
}

uint8_t Button_1_Raw(void) {
    uint8_t level = (BTN1_PORT->IDR & (1U << BTN1_PIN)) ? 1U : 0U;
    return BTN_EXT_ACTIVE_LOW ? (level == 0U) : (level == 1U);
}

uint8_t Button_2_Raw(void) {
    uint8_t level = (BTN2_PORT->IDR & (1U << BTN2_PIN)) ? 1U : 0U;
    return BTN_EXT_ACTIVE_LOW ? (level == 0U) : (level == 1U);
}

/* ============================================================================
 * Сервопривод
 * ============================================================================ */

// Задаёт длительность импульса в микросекундах с жёсткой защитой границ
void Servo_SetPulse(uint16_t pulse_us) {
    if (pulse_us < SERVO_PULSE_MIN) {
        pulse_us = SERVO_PULSE_MIN;
    } else if (pulse_us > SERVO_PULSE_MAX) {
        pulse_us = SERVO_PULSE_MAX;
    }
    TIM1->CCR1 = pulse_us;
}

// Переводит угол (0..180°) в длительность импульса и обновляет ШИМ
void Servo_SetAngle(uint8_t angle_deg) {
    if (angle_deg > 180U) {
        angle_deg = 180U;
    }
    // Приводим angle_deg к uint32_t, чтобы избежать переполнения (180 * 2000 = 360 000 > 65535)
    uint16_t pulse = SERVO_PULSE_MIN +
                     (uint16_t)(((uint32_t)angle_deg * (SERVO_PULSE_MAX - SERVO_PULSE_MIN)) / 180U);
    Servo_SetPulse(pulse);
}

// Снимает управляющие импульсы (серва перестаёт удерживать вал — пригодится для режима Выкл)
void Servo_Release(void) {
    TIM1->CCR1 = 0U;
}

/* ============================================================================
 * АЦП (потенциометр)
 * ============================================================================ */

// Одиночное чтение указанного канала методом опроса (polling), возвращает 0..4095
uint16_t ADC_ReadRaw(uint8_t channel) {
    // Проверяем и сбрасываем флаг переполнения OVR именно в регистре SR (в методичке опечатка с CR1)
    if (ADC1->SR & ADC_SR_OVR) {
        ADC1->SR &= ~ADC_SR_OVR;
    }

    // Указываем номер канала в SQ1
    ADC1->SQR3 &= ~ADC_SQR3_SQ1;
    ADC1->SQR3 |= ((uint32_t)channel << ADC_SQR3_SQ1_Pos);

    // Программный запуск преобразования
    ADC1->CR2 |= ADC_CR2_SWSTART;

    // Ждём, пока аппаратный модуль завершит оцифровку (флаг EOC станет 1)
    while ((ADC1->SR & ADC_SR_EOC) == 0U);

    // Чтение регистра DR возвращает 12-битный результат и автоматически сбрасывает флаг EOC
    return (uint16_t)(ADC1->DR & 0x0FFFU);
}

// Усреднение нескольких замеров подряд для подавления шума потенциометра
uint16_t ADC_ReadAvg(uint8_t channel, uint8_t samples) {
    if (samples == 0U) {
        return ADC_ReadRaw(channel);
    }

    uint32_t sum = 0U;
    for (uint8_t i = 0U; i < samples; i++) {
        sum += ADC_ReadRaw(channel);
    }
    return (uint16_t)(sum / samples);
}

// Линейное масштабирование кода АЦП (0..4095) в нужный диапазон [out_min .. out_max]
uint32_t ADC_Map(uint16_t adc_val, uint32_t out_min, uint32_t out_max) {
    if (adc_val > 4095U) {
        adc_val = 4095U;
    }
    if (out_max < out_min) {
        return out_min;
    }
    return out_min + (((uint32_t)adc_val * (out_max - out_min)) / 4095U);
}

/* ============================================================================
 * Умный обработчик кнопок: антидребезг + короткое/длинное нажатие
 * ============================================================================ */

// Внутренняя структура состояния одной кнопки (видна только внутри periph.c)
typedef struct {
    uint8_t  raw_prev;     // Сырой уровень на прошлом шаге опроса
    uint8_t  stable;       // Подтверждённое состояние после антидребезга (0 или 1)
    uint32_t change_time;  // Время (sys_ms), когда сырой уровень изменился последний раз
    uint32_t press_time;   // Время (sys_ms), когда кнопка стабильно нажалась
    uint8_t  long_fired;   // Флаг: длинное нажатие уже сработало в этом удержании
    uint8_t  short_event;  // Событие короткого клика (сбрасывается при чтении)
    uint8_t  long_event;   // Событие длинного нажатия (сбрасывается при чтении)
    uint8_t  click_event;  // Событие обычного нажатия по фронту (сбрасывается при чтении)
} Button_t;

// Три экземпляра структур (global static автоматически обнуляется при старте)
static Button_t btn_user;
static Button_t btn_1;
static Button_t btn_2;

// Общая логика обработки одной кнопки
static void Button_Process(Button_t *btn, uint8_t raw_now, uint8_t use_long_press) {
    // 1. Если сигнал дёрнулся (нажатие или дребезг) — перезапускаем таймер стабильности
    if (raw_now != btn->raw_prev) {
        btn->raw_prev = raw_now;
        btn->change_time = sys_ms;
    }

    // 2. Если сигнал не менялся хотя бы BTN_DEBOUNCE_MS (30 мс) — считаем его стабильным
    if ((sys_ms - btn->change_time) >= BTN_DEBOUNCE_MS) {
        if (raw_now != btn->stable) {
            btn->stable = raw_now;

            if (btn->stable == 1U) {
                // Фронт нажатия: кнопка перешла 0 -> 1
                btn->press_time = sys_ms;
                btn->long_fired = 0U;

                // Обычные кнопки (BTN1, BTN2) срабатывают мгновенно при нажатии
                if (!use_long_press) {
                    btn->click_event = 1U;
                }
            } else {
                // Фронт отпускания: кнопка перешла 1 -> 0
                // Для B1 короткий клик фиксируем при отпускании, если не было длинного удержания
                if (use_long_press && (btn->long_fired == 0U)) {
                    btn->short_event = 1U;
                }
            }
        }
    }

    // 3. Проверка длинного удержания (только для B1, срабатывает сразу на 1.5 с, не дожидаясь отпускания)
    if (use_long_press && (btn->stable == 1U) && (btn->long_fired == 0U)) {
        if ((sys_ms - btn->press_time) >= BTN_LONG_PRESS_MS) {
            btn->long_fired = 1U;
            btn->long_event = 1U;
        }
    }
}

// Вызывается в главном цикле while(1) без задержек
void Buttons_Update(void) {
    Button_Process(&btn_user, Button_User_Raw(), 1U);  // B1: короткое + длинное нажатие
    Button_Process(&btn_1,    Button_1_Raw(),    0U);  // BTN1: мгновенный клик
    Button_Process(&btn_2,    Button_2_Raw(),    0U);  // BTN2: мгновенный клик
}

// Геттеры событий (паттерн «прочитал — сбросил»)
uint8_t Button_User_ShortPress(void) {
    if (btn_user.short_event) {
        btn_user.short_event = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t Button_User_LongPress(void) {
    if (btn_user.long_event) {
        btn_user.long_event = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t Button_1_Clicked(void) {
    if (btn_1.click_event) {
        btn_1.click_event = 0U;
        return 1U;
    }
    return 0U;
}

uint8_t Button_2_Clicked(void) {
    if (btn_2.click_event) {
        btn_2.click_event = 0U;
        return 1U;
    }
    return 0U;
}