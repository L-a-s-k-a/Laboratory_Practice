#include "gate.h"
#include "init.h"
#include "it_handlers.h"
#include "periph.h"

/* --- Длительности импульсов крайних положений (в микросекундах) --- */
#define GATE_PULSE_CLOSED  (SERVO_PULSE_MIN + ((uint32_t)SERVO_ANGLE_CLOSED * (SERVO_PULSE_MAX - SERVO_PULSE_MIN)) / 180U)
#define GATE_PULSE_OPEN    (SERVO_PULSE_MIN + ((uint32_t)SERVO_ANGLE_OPEN   * (SERVO_PULSE_MAX - SERVO_PULSE_MIN)) / 180U)

#define SERVO_UPDATE_MS    20U   // Шаг обновления ШИМ = 20 мс (в такт с 50 Гц сервы)
#define CFG_FLASH_MS       200U  // Длительность вспышки всех диодов при сохранении

/* --- Рабочие настройки (можно смотреть в реальном времени в отладчике) --- */
GateConfig_t gate_cfg;

/* --- Внутренние переменные конечного автомата --- */
static SystemMode_t current_mode = MODE_AUTO;
static GateState_t  gate_state   = GATE_CLOSED;

static uint16_t current_pulse        = 0U;
static uint16_t move_start_pulse     = 0U;
static uint16_t move_target_pulse    = 0U;
static uint32_t move_start_ms        = 0U;
static uint32_t move_duration_ms     = 0U;
static uint32_t last_servo_update_ms = 0U;

static uint32_t open_start_ms          = 0U;
static uint8_t  pass_reconfirm_pending = 0U; // Повторный запрос BTN1 в Пропускном, пока ворота ещё открыты/закрываются

static uint8_t  flash_active   = 0U;
static uint32_t flash_start_ms = 0U;

/* ============================================================================
 * Вспомогательные внутренние функции
 * ============================================================================ */

// Сброс всех 3 параметров на заводские значения
static void Gate_LoadDefaults(void) {
    gate_cfg.open_time_ms  = GATE_OPEN_DEFAULT_MS;
    gate_cfg.hold_time_ms  = GATE_HOLD_DEFAULT_MS;
    gate_cfg.close_time_ms = GATE_CLOSE_DEFAULT_MS;
}

// Запуск короткой неблокирующей вспышки всех 4 светодиодов (подтверждение сохранения/сброса)
static void Gate_TriggerFlash(void) {
    flash_active = 1U;
    flash_start_ms = sys_ms;
}

// Атомарная установка состояния всех 4 светодиодов одной записью в BSRR (без микро-мерцаний)
static void LED_Apply(uint8_t green, uint8_t orange, uint8_t red, uint8_t blue) {
    uint32_t bsrr = 0U;
    bsrr |= green  ? (1U << LED_GREEN_PIN)  : (1U << (LED_GREEN_PIN + 16U));
    bsrr |= orange ? (1U << LED_ORANGE_PIN) : (1U << (LED_ORANGE_PIN + 16U));
    bsrr |= red    ? (1U << LED_RED_PIN)    : (1U << (LED_RED_PIN + 16U));
    bsrr |= blue   ? (1U << LED_BLUE_PIN)   : (1U << (LED_BLUE_PIN + 16U));
    LED_PORT->BSRR = bsrr;
}

// Запуск плавного перемещения створки из текущей позиции в целевую
static void Gate_StartMove(uint16_t target_pulse, GateState_t next_state, uint32_t full_time_ms) {
    if (current_pulse == target_pulse) {
        gate_state = (next_state == GATE_OPENING) ? GATE_OPEN : GATE_CLOSED;
        if (gate_state == GATE_OPEN) {
            open_start_ms = sys_ms;
        }
        return;
    }

    move_start_pulse  = current_pulse;
    move_target_pulse = target_pulse;
    move_start_ms     = sys_ms;

    uint32_t dist = (target_pulse > current_pulse)
                    ? (uint32_t)(target_pulse - current_pulse)
                    : (uint32_t)(current_pulse - target_pulse);

    uint32_t span = (GATE_PULSE_OPEN > GATE_PULSE_CLOSED)
                    ? (uint32_t)(GATE_PULSE_OPEN - GATE_PULSE_CLOSED)
                    : 1U;

    // Пропорциональное время хода: если развернули створку на полпути, скорость сохранится
    move_duration_ms = (dist * full_time_ms) / span;
    if (move_duration_ms == 0U) {
        move_duration_ms = 1U;
    }

    gate_state = next_state;
}

// Плавное изменение ШИМ по линейной интерполяции времени
static void Gate_ProcessMotion(void) {
    if ((gate_state != GATE_OPENING) && (gate_state != GATE_CLOSING)) {
        return;
    }

    if ((sys_ms - last_servo_update_ms) < SERVO_UPDATE_MS) {
        return;
    }
    last_servo_update_ms = sys_ms;

    uint32_t elapsed = sys_ms - move_start_ms;
    if (elapsed >= move_duration_ms) {
        // Доехали до конечной точки
        current_pulse = move_target_pulse;
        Servo_SetPulse(current_pulse);

        if (gate_state == GATE_OPENING) {
            gate_state = GATE_OPEN;
            open_start_ms = sys_ms;
        } else {
            gate_state = GATE_CLOSED;
            // Если в пропускном режиме во время закрытия уже нажали BTN1, сразу ждём BTN2
            if ((current_mode == MODE_PASS) && pass_reconfirm_pending) {
                pass_reconfirm_pending = 0U;
                gate_state = GATE_WAIT_CONFIRM;
            }
        }
        return;
    }

    // Вычисляем промежуточную длительность импульса точно по прошедшему времени
    if (move_target_pulse > move_start_pulse) {
        uint32_t delta = ((uint32_t)(move_target_pulse - move_start_pulse) * elapsed) / move_duration_ms;
        current_pulse = move_start_pulse + (uint16_t)delta;
    } else {
        uint32_t delta = ((uint32_t)(move_start_pulse - move_target_pulse) * elapsed) / move_duration_ms;
        current_pulse = move_start_pulse - (uint16_t)delta;
    }
    Servo_SetPulse(current_pulse);
}

/* ============================================================================
 * Публичные функции модуля
 * ============================================================================ */

void Gate_Init(void) {
    Gate_LoadDefaults();

    current_mode           = MODE_AUTO;
    gate_state             = GATE_CLOSED;
    pass_reconfirm_pending = 0U;
    flash_active           = 0U;

    current_pulse = (uint16_t)GATE_PULSE_CLOSED;
    Servo_SetPulse(current_pulse);
    last_servo_update_ms = sys_ms;
}

void Gate_Update(void) {
    // 1. Забираем все события кнопок разом (чтобы в режиме Выкл они не копились «впрок»)
    uint8_t b1_short = Button_User_ShortPress();
    uint8_t b1_long  = Button_User_LongPress();
    uint8_t btn1     = Button_1_Clicked();
    uint8_t btn2     = Button_2_Clicked();

    // 2. Длинное нажатие B1 (1.5 с): немедленное выключение или включение системы
    if (b1_long) {
        if (current_mode != MODE_OFF) {
            current_mode           = MODE_OFF;
            gate_state             = GATE_STOPPED;
            pass_reconfirm_pending = 0U;
            flash_active           = 0U;
            Servo_Release();  // Снимаем ШИМ — привод полностью остановлен
        } else {
            current_mode           = MODE_AUTO;
            pass_reconfirm_pending = 0U;
            Servo_SetPulse(current_pulse); // Возвращаем удержание текущего угла
            gate_state = (current_pulse == (uint16_t)GATE_PULSE_CLOSED) ? GATE_CLOSED : GATE_STOPPED;
        }
        return;
    }

    // В режиме Выкл все остальные команды игнорируются
    if (current_mode == MODE_OFF) {
        return;
    }

    // 3. Короткое нажатие B1: переключение режимов по кругу
    if (b1_short) {
        pass_reconfirm_pending = 0U;

        if (current_mode == MODE_CFG_CLOSE) {
            current_mode = MODE_AUTO;
        } else {
            current_mode = (SystemMode_t)(current_mode + 1U);
        }

        if (current_mode >= MODE_CFG_OPEN) {
            // При входе в Настройку замораживаем текущее движение
            if ((gate_state == GATE_OPENING) || (gate_state == GATE_CLOSING) || (gate_state == GATE_WAIT_CONFIRM)) {
                gate_state = GATE_STOPPED;
            }
        } else {
            // В рабочих режимах сбрасываем незавершённое подтверждение пропуска
            if (gate_state == GATE_WAIT_CONFIRM) {
                gate_state = GATE_CLOSED;
            }
            // Если ворота остались открытыми и мы перешли в Авто/Пропускной — запускаем отсчёт удержания
            if ((gate_state == GATE_OPEN) && (current_mode != MODE_MANUAL)) {
                open_start_ms = sys_ms;
            }
        }
    }

    // 4. Логика активного режима
    switch (current_mode) {
        case MODE_AUTO:
            if (btn1) {
                if (gate_state == GATE_OPEN) {
                    // Повторная команда сбрасывает таймер ожидания
                    open_start_ms = sys_ms;
                } else if (gate_state != GATE_OPENING) {
                    // Открываем из закрытого, закрывающегося или остановленного состояния
                    Gate_StartMove((uint16_t)GATE_PULSE_OPEN, GATE_OPENING, gate_cfg.open_time_ms);
                }
            }
            // Автозакрытие по истечении времени ожидания
            if ((gate_state == GATE_OPEN) && ((sys_ms - open_start_ms) >= gate_cfg.hold_time_ms)) {
                Gate_StartMove((uint16_t)GATE_PULSE_CLOSED, GATE_CLOSING, gate_cfg.close_time_ms);
            }
            break;

        case MODE_MANUAL:
            if (btn1 && (gate_state != GATE_OPEN) && (gate_state != GATE_OPENING)) {
                Gate_StartMove((uint16_t)GATE_PULSE_OPEN, GATE_OPENING, gate_cfg.open_time_ms);
            }
            if (btn2 && (gate_state != GATE_CLOSED) && (gate_state != GATE_CLOSING)) {
                Gate_StartMove((uint16_t)GATE_PULSE_CLOSED, GATE_CLOSING, gate_cfg.close_time_ms);
            }
            break;

        case MODE_PASS:
            if (btn1) {
                if ((gate_state == GATE_CLOSED) || (gate_state == GATE_STOPPED)) {
                    gate_state = GATE_WAIT_CONFIRM;
                } else if ((gate_state == GATE_OPEN) || (gate_state == GATE_CLOSING)) {
                    pass_reconfirm_pending = 1U;
                }
            }
            if (btn2) {
                if (gate_state == GATE_WAIT_CONFIRM) {
                    Gate_StartMove((uint16_t)GATE_PULSE_OPEN, GATE_OPENING, gate_cfg.open_time_ms);
                } else if (pass_reconfirm_pending) {
                    pass_reconfirm_pending = 0U;
                    if (gate_state == GATE_OPEN) {
                        open_start_ms = sys_ms;
                    } else if (gate_state == GATE_CLOSING) {
                        Gate_StartMove((uint16_t)GATE_PULSE_OPEN, GATE_OPENING, gate_cfg.open_time_ms);
                    }
                }
            }
            // Автозакрытие по истечении времени ожидания
            if ((gate_state == GATE_OPEN) && ((sys_ms - open_start_ms) >= gate_cfg.hold_time_ms)) {
                Gate_StartMove((uint16_t)GATE_PULSE_CLOSED, GATE_CLOSING, gate_cfg.close_time_ms);
            }
            break;

        case MODE_CFG_OPEN:
            if (btn1) {
                uint16_t adc = ADC_ReadAvg(POT_ADC_CHANNEL, 16U);
                gate_cfg.open_time_ms = ADC_Map(adc, GATE_OPEN_MIN_MS, GATE_OPEN_MAX_MS);
                Gate_TriggerFlash();
            }
            if (btn2) {
                Gate_LoadDefaults();
                Gate_TriggerFlash();
            }
            break;

        case MODE_CFG_HOLD:
            if (btn1) {
                uint16_t adc = ADC_ReadAvg(POT_ADC_CHANNEL, 16U);
                gate_cfg.hold_time_ms = ADC_Map(adc, GATE_HOLD_MIN_MS, GATE_HOLD_MAX_MS);
                Gate_TriggerFlash();
            }
            if (btn2) {
                Gate_LoadDefaults();
                Gate_TriggerFlash();
            }
            break;

        case MODE_CFG_CLOSE:
            if (btn1) {
                uint16_t adc = ADC_ReadAvg(POT_ADC_CHANNEL, 16U);
                gate_cfg.close_time_ms = ADC_Map(adc, GATE_CLOSE_MIN_MS, GATE_CLOSE_MAX_MS);
                Gate_TriggerFlash();
            }
            if (btn2) {
                Gate_LoadDefaults();
                Gate_TriggerFlash();
            }
            break;

        case MODE_OFF:
        default:
            break;
    }

    // 5. Обновляем плавное перемещение сервопривода
    Gate_ProcessMotion();
}

void LEDs_Update(void) {
    // Приоритет 1: короткая вспышка всех 4 диодов при сохранении или сбросе параметров
    if (flash_active) {
        if ((sys_ms - flash_start_ms) < CFG_FLASH_MS) {
            LED_Apply(1U, 1U, 1U, 1U);
            return;
        }
        flash_active = 0U;
    }

    // Генераторы мигания на базе sys_ms (без дополнительных таймеров)
    uint8_t blink_fast = ((sys_ms / 100U) % 2U) == 0U;  // 5 Гц (ворота в движении)
    uint8_t blink_med  = ((sys_ms / 250U) % 2U) == 0U;  // 2 Гц (ожидание подтверждения)
    uint8_t blink_slow = ((sys_ms / 500U) % 2U) == 0U;  // 1 Гц (открыты / маркер Настройки)

    uint8_t g = 0U, o = 0U, r = 0U, b = 0U;

    switch (current_mode) {
        case MODE_AUTO:
            if ((gate_state == GATE_OPENING) || (gate_state == GATE_CLOSING)) g = blink_fast;
            else if (gate_state == GATE_OPEN)                                 g = blink_slow;
            else                                                              g = 1U;
            break;

        case MODE_MANUAL:
            if ((gate_state == GATE_OPENING) || (gate_state == GATE_CLOSING)) b = blink_fast;
            else if (gate_state == GATE_OPEN)                                 b = blink_slow;
            else                                                              b = 1U;
            break;

        case MODE_PASS:
            if ((gate_state == GATE_WAIT_CONFIRM) || pass_reconfirm_pending) {
                o = blink_med;
                r = !blink_med;  // Перемигивание оранжевого и красного
            } else if ((gate_state == GATE_OPENING) || (gate_state == GATE_CLOSING)) {
                o = blink_fast;
            } else if (gate_state == GATE_OPEN) {
                o = blink_slow;
            } else {
                o = 1U;
            }
            break;

        case MODE_CFG_OPEN:
            r = blink_slow;
            g = 1U;
            break;

        case MODE_CFG_HOLD:
            r = blink_slow;
            o = 1U;
            break;

        case MODE_CFG_CLOSE:
            r = blink_slow;
            b = 1U;
            break;

        case MODE_OFF:
            r = 1U;
            break;
    }

    LED_Apply(g, o, r, b);
}